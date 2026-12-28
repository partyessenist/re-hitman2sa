#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <string.h>

void __fastcall ReportSoundError(HRESULT result, const char* message)
{
    // This build constructs the diagnostic locally and discards it.
    char text[512];
    strcpy(text, message);
    strcat(text, " ");
    switch (result)
    {
    case DS_OK:
        strcat(text, "The method succeeded.");
        break;
    case DS_NO_VIRTUALIZATION:
        strcat(text, "The buffer was created, but another 3-D algorithm was substituted.");
        break;
    case DS_INCOMPLETE:
        strcat(text, "The method succeeded, but not all the optional effects were obtained.");
        break;
    case DSERR_ACCESSDENIED:
        strcat(text, "The request failed because access was denied.");
        break;
    case DSERR_ALLOCATED:
        strcat(text, "The request failed because resources, such as a priority level, were already in use by another caller.");
        break;
    case DSERR_ALREADYINITIALIZED:
        strcat(text, "The object is already initialized.");
        break;
    case DSERR_BADFORMAT:
        strcat(text, "The specified wave format is not supported.");
        break;
    case DSERR_BADSENDBUFFERGUID:
        strcat(text, "The GUID specified in an audiopath file does not match a valid mix-in buffer.");
        break;
    case DSERR_BUFFERLOST:
        strcat(text, "The buffer memory has been lost and must be restored.");
        break;
    case DSERR_BUFFERTOOSMALL:
        strcat(text, "The buffer size is not great enough to enable effects processing.");
        break;
    case DSERR_CONTROLUNAVAIL:
        strcat(text, "The buffer control (volume, pan, and so on) requested by the caller is not available.");
        break;
    case DSERR_DS8_REQUIRED:
        strcat(text, "A DirectSound object of class CLSID_DirectSound8 or later is required for the requested functionality. For more information, see IDirectSound8.");
        break;
    case DSERR_GENERIC:
        strcat(text, "An undetermined error occurred inside the DirectSound subsystem.");
        break;
    case DSERR_INVALIDCALL:
        strcat(text, "This function is not valid for the current state of this object.");
        break;
    case DSERR_INVALIDPARAM:
        strcat(text, "An invalid parameter was passed to the returning function.");
        break;
    case DSERR_NOAGGREGATION:
        strcat(text, "The object does not support aggregation.");
        break;
    case DSERR_NODRIVER:
        strcat(text, "No sound driver is available for use, or the given GUID is not a valid DirectSound device ID.");
        break;
    case DSERR_NOINTERFACE:
        strcat(text, "The requested COM interface is not available.");
        break;
    case DSERR_OBJECTNOTFOUND:
        strcat(text, "The requested object was not found.");
        break;
    case DSERR_OTHERAPPHASPRIO:
        strcat(text, "Another application has a higher priority level, preventing this call from succeeding.");
        break;
    case DSERR_OUTOFMEMORY:
        strcat(text, "The DirectSound subsystem could not allocate sufficient memory to complete the caller's request.");
        break;
    case DSERR_PRIOLEVELNEEDED:
        strcat(text, "The caller does not have the priority level required for the function to succeed.");
        break;
    case DSERR_SENDLOOP:
        strcat(text, "A circular loop of send effects was detected.");
        break;
    case DSERR_UNINITIALIZED:
        strcat(text, "The IDirectSound8::Initialize method has not been called or has not been called successfully before other methods were called.");
        break;
    case DSERR_UNSUPPORTED:
        strcat(text, "The function called is not supported at this time.");
        break;
    default:
        strcat(text, "Not yet recorded return value");
        break;
    }
}
