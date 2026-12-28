#ifndef REH2_CUTREQUEST_INLINE_H
#define REH2_CUTREQUEST_INLINE_H

#include "engine/enginedata/scenecom_inline.h"
#include "engine/zstdlib/reftab.h"

// LINKREFTAB::Add returns the payload. GetRefPtrNr returns the target.
struct CutSequenceRequest
{
    REF caller;
    unsigned int message;

    static LINKREFTAB* Queue()
    {
        return reinterpret_cast<LINKREFTAB*>((unsigned int)ReadSceneCom("16_9_Queue"));
    }

    static CutSequenceRequest* FromWords(REF* words)
    {
        return reinterpret_cast<CutSequenceRequest*>(words);
    }

    static void Pop(LINKREFTAB* queue, REF& target, REF& caller, unsigned short& message)
    {
        REF* entry = queue->GetRefPtrNr(0);
        CutSequenceRequest* request = FromWords(entry + 1);
        target = *entry;
        caller = request->caller;
        message = (unsigned short)request->message;
        queue->Remove(target);
    }
};

#endif
