#include "CrashHandlerSubsystem.h"
#include "Misc/CoreDelegates.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "HttpModule.h"
#include "Async/Async.h"
#include "MachineSpecsUtility.h"
#include "curl/curl.h"
#include <string>
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"

void UCrashHandlerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    const FString ConfigPath = FPaths::ProjectSavedDir() / TEXT("CrashHandler.ini");
    GConfig->LoadFile(ConfigPath);
    GConfig->GetString(TEXT("CrashHandler"), TEXT("DiscordWebhookURL"), DiscordWebhookURL, ConfigPath);
    GConfig->GetString(TEXT("CrashHandler"), TEXT("RecipientEmail"), RecipientEmail, ConfigPath);
    GConfig->GetString(TEXT("CrashHandler"), TEXT("SenderEmail"), SenderEmail, ConfigPath);
    GConfig->GetString(TEXT("CrashHandler"), TEXT("EmailAppPassword"), EmailAppPassword, ConfigPath);

    CrashDelegateHandle = FCoreDelegates::OnHandleSystemError.AddUObject(this, &UCrashHandlerSubsystem::HandleCrash);
    
    const FString PendingPath = FPaths::ProjectSavedDir() / TEXT("PendingCrashReport.txt");

    FString PendingStatus;

    if (FFileHelper::LoadFileToString(PendingStatus, *PendingPath))
    {
        if (PendingStatus.TrimStartAndEnd() == TEXT("DiscordSent"))
        {
            SendCrashEmail();
        }
        else
        {
            SendCrashReport();
        }
    }
    else
    {
        const FString Report = UMachineSpecsUtility::BuildMachineReport();

        if (UMachineSpecsUtility::SaveMachineReport(Report))
        {
            UE_LOG(LogTemp, Display, TEXT("Crash Handler: Initial machine report saved."));
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Crash Handler: Failed to save initial machine report."));
        }
    }
}

void UCrashHandlerSubsystem::Deinitialize()
{
    FCoreDelegates::OnHandleSystemError.Remove(CrashDelegateHandle);
    Super::Deinitialize();
}

FString UCrashHandlerSubsystem::GetReportPath() const
{
    return UMachineSpecsUtility::GetReportPath();
}

void UCrashHandlerSubsystem::HandleCrash()
{
    const FString PendingPath = FPaths::ProjectSavedDir() / TEXT("PendingCrashReport.txt");

    if (!FFileHelper::SaveStringToFile(TEXT("Pending"), *PendingPath))
        return;

    if (IsInGameThread())
    {
        const FString Report = UMachineSpecsUtility::BuildMachineReport();
        UMachineSpecsUtility::SaveMachineReport(Report);

        SendCrashReport();
    }
}

void UCrashHandlerSubsystem::TestCrashReport()
{
    SendCrashReport();
}

void UCrashHandlerSubsystem::SendCrashReport()
{
    if (DiscordWebhookURL.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("Crash Handler: Missing webhook URL."));
        return;
    }

    FString Report;
    if (!FFileHelper::LoadFileToString(Report, *GetReportPath()))
    {
        UE_LOG(LogTemp, Warning, TEXT("Crash Handler: MachineSpecs.txt not found."));
        return;
    }

    const FString Boundary = TEXT("EstivalCrashReportBoundary");
    const FString Body =
        TEXT("--") + Boundary + TEXT("\r\n")
        TEXT("Content-Disposition: form-data; name=\"payload_json\"\r\n")
        TEXT("Content-Type: application/json\r\n\r\n")
        TEXT("{\"content\":\"Estival Crash Report\"}\r\n")
        + TEXT("--") + Boundary + TEXT("\r\n")
        TEXT("Content-Disposition: form-data; name=\"files[0]\"; filename=\"MachineSpecs.txt\"\r\n")
        TEXT("Content-Type: text/plain\r\n\r\n")
        + Report + TEXT("\r\n--") + Boundary + TEXT("--\r\n");

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(DiscordWebhookURL);
    Request->SetVerb(TEXT("POST"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("multipart/form-data; boundary=") + Boundary);
    Request->SetContentAsString(Body);

    Request->OnProcessRequestComplete().BindLambda(
[WeakThis = TWeakObjectPtr<UCrashHandlerSubsystem>(this)](FHttpRequestPtr Req, FHttpResponsePtr Response, bool bSuccess)        {
            if (bSuccess && Response.IsValid() && EHttpResponseCodes::IsOk(Response->GetResponseCode()))
            {
                UE_LOG(LogTemp, Display, TEXT("Crash report sent successfully."));
                if (WeakThis.IsValid())
                {
                    const FString PendingPath = FPaths::ProjectSavedDir() / TEXT("PendingCrashReport.txt");
                    if (FFileHelper::SaveStringToFile(TEXT("DiscordSent"), *PendingPath))
                    {
                        WeakThis->SendCrashEmail();
                    }
                    else
                    {
                        UE_LOG(LogTemp, Error, TEXT("Crash Handler: Failed to save delivery status."));
                    }
                }
            }
            else
            {
                UE_LOG(LogTemp, Error, TEXT("Crash report failed. HTTP: %d | Response: %s"),
                  Response.IsValid() ? Response->GetResponseCode() : -1,
                  Response.IsValid() ? *Response->GetContentAsString() : TEXT("No response"));
            }
        });

    Request->ProcessRequest();
}
void UCrashHandlerSubsystem::SendCrashEmail()
{
    if (SenderEmail.IsEmpty() || RecipientEmail.IsEmpty() || EmailAppPassword.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("Crash Handler: SMTP settings missing."));
        return;
    }

    FString Report;
    if (!FFileHelper::LoadFileToString(Report, *GetReportPath()))
    {
        UE_LOG(LogTemp, Warning, TEXT("Crash Handler: MachineSpecs.txt not found."));
        return;
    }

    const FString Sender = SenderEmail;
    const FString Recipient = RecipientEmail;
    const FString Password = EmailAppPassword;

    Async(EAsyncExecution::ThreadPool, [Sender, Recipient, Password, Report]()
    {
        CURL* Curl = curl_easy_init();
        if (!Curl)
        {
            UE_LOG(LogTemp, Error, TEXT("Crash Handler: SMTP initialization failed."));
            return;
        }

        curl_slist* Recipients = nullptr;
        curl_slist* Headers = nullptr;
        curl_mime* Mime = curl_mime_init(Curl);

        const std::string SenderUtf8 = TCHAR_TO_UTF8(*Sender);
        const std::string RecipientUtf8 = TCHAR_TO_UTF8(*Recipient);
        const std::string PasswordUtf8 = TCHAR_TO_UTF8(*Password);
        const std::string ReportUtf8 = TCHAR_TO_UTF8(*Report);

        const std::string FromHeader = "From: " + SenderUtf8;
        const std::string ToHeader = "To: " + RecipientUtf8;

        Headers = curl_slist_append(Headers, FromHeader.c_str());
        Headers = curl_slist_append(Headers, ToHeader.c_str());
        Headers = curl_slist_append(Headers, "Subject: Estival Crash Report");
        Recipients = curl_slist_append(Recipients, RecipientUtf8.c_str());

        
        curl_mimepart* TextPart = curl_mime_addpart(Mime);
        curl_mime_data(TextPart, "Project Estival encountered a fatal crash. Machine report attached.", CURL_ZERO_TERMINATED);
        curl_mime_type(TextPart, "text/plain; charset=utf-8");

     
        curl_mimepart* ReportPart = curl_mime_addpart(Mime);
        curl_mime_data(ReportPart, ReportUtf8.c_str(), ReportUtf8.size());
        curl_mime_filename(ReportPart, "MachineSpecs.txt");
        curl_mime_type(ReportPart, "text/plain; charset=utf-8");
        curl_mime_encoder(ReportPart, "base64");

       
        curl_easy_setopt(Curl, CURLOPT_URL, "smtp://smtp.gmail.com:587");
        curl_easy_setopt(Curl, CURLOPT_USERNAME, SenderUtf8.c_str());
        curl_easy_setopt(Curl, CURLOPT_PASSWORD, PasswordUtf8.c_str());
        curl_easy_setopt(Curl, CURLOPT_USE_SSL, CURLUSESSL_ALL);
        curl_easy_setopt(Curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(Curl, CURLOPT_SSL_VERIFYHOST, 2L);
        curl_easy_setopt(Curl, CURLOPT_SSL_OPTIONS, CURLSSLOPT_NATIVE_CA);

        curl_easy_setopt(Curl, CURLOPT_MAIL_FROM, SenderUtf8.c_str());
        curl_easy_setopt(Curl, CURLOPT_MAIL_RCPT, Recipients);
        curl_easy_setopt(Curl, CURLOPT_HTTPHEADER, Headers);
        curl_easy_setopt(Curl, CURLOPT_MIMEPOST, Mime);
        curl_easy_setopt(Curl, CURLOPT_CONNECTTIMEOUT, 15L);
        curl_easy_setopt(Curl, CURLOPT_TIMEOUT, 60L);

        const CURLcode Result = curl_easy_perform(Curl);

        if (Result == CURLE_OK)
        {
            UE_LOG(LogTemp, Display, TEXT("Crash Handler: Email sent successfully."));

            const FString PendingPath = FPaths::ProjectSavedDir() / TEXT("PendingCrashReport.txt");
            IFileManager::Get().Delete(*PendingPath);
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Crash Handler: Email failed: %s"), UTF8_TO_TCHAR(curl_easy_strerror(Result)));
        }

        curl_mime_free(Mime);
        curl_slist_free_all(Recipients);
        curl_slist_free_all(Headers);
        curl_easy_cleanup(Curl);
    });
}
