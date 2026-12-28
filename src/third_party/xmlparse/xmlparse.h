#ifndef REH2_XMLPARSE_H
#define REH2_XMLPARSE_H

struct XML_ParserStruct;
typedef XML_ParserStruct* XML_Parser;

typedef void __fastcall XML_StartElementHandler(void*, const char*, const char**);
typedef void __fastcall XML_EndElementHandler(void*, const char*);
typedef void __fastcall XML_CharacterDataHandler(void*, const char*, int);
typedef void __fastcall XML_ProcessingInstructionHandler(void*, const char*, const char*);
typedef void __fastcall XML_DefaultHandler(void*, const char*, int);
typedef void __fastcall XML_UnparsedEntityDeclHandler(
    void*, const char*, const char*, const char*, const char*, const char*);
typedef void __fastcall XML_NotationDeclHandler(
    void*, const char*, const char*, const char*, const char*);
typedef int __fastcall XML_NotStandaloneHandler(void*);
typedef void __fastcall XML_StartNamespaceDeclHandler(void*, const char*, const char*);
typedef void __fastcall XML_EndNamespaceDeclHandler(void*, const char*);

extern "C" {
XML_Parser __fastcall XML_ParserCreate(const char*, void* (*)(unsigned),
    void* (*)(void*, unsigned), void (*)(void*));
void __fastcall XML_ParserFree(XML_Parser);
int __fastcall XML_Parse(XML_Parser, const char*, int, int);
int __fastcall XML_GetErrorCode(XML_Parser);
unsigned long __fastcall XML_GetCurrentLineNumber(XML_Parser);

void __fastcall XML_SetUserData(XML_Parser, void*);
void __fastcall XML_SetElementHandler(XML_Parser, XML_StartElementHandler*, XML_EndElementHandler*);
void __fastcall XML_SetCharacterDataHandler(XML_Parser, XML_CharacterDataHandler*);
void __fastcall XML_SetProcessingInstructionHandler(XML_Parser, XML_ProcessingInstructionHandler*);
void __fastcall XML_SetDefaultHandler(XML_Parser, XML_DefaultHandler*);
void __fastcall XML_SetUnparsedEntityDeclHandler(XML_Parser, XML_UnparsedEntityDeclHandler*);
void __fastcall XML_SetNotationDeclHandler(XML_Parser, XML_NotationDeclHandler*);
void __fastcall XML_SetNotStandaloneHandler(XML_Parser, XML_NotStandaloneHandler*);
void __fastcall XML_SetNamespaceDeclHandler(XML_Parser,
    XML_StartNamespaceDeclHandler*, XML_EndNamespaceDeclHandler*);
}

#endif
