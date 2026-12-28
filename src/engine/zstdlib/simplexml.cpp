#include "simplexml.h"
#include "externmemory.h"
#include "engine/system/module_new.h"
#include <string.h>

SimpleXML::SimpleXML(bool initialize)
    : m_parser(0)
{
    if (initialize)
        ResetParser();
}

SimpleXML::~SimpleXML()
{
    if (m_parser)
        XML_ParserFree(m_parser);
}

void __fastcall OnStartElement(void* data, const char* name, const char** atts)
{
    static_cast<SimpleXML*>(data)->startElement(name, atts);
}

void __fastcall OnEndElement(void* data, const char* name)
{
    static_cast<SimpleXML*>(data)->endElement(name);
}

void __fastcall OnStartNamespaceDecl(void* data, const char* prefix, const char* uri)
{
    static_cast<SimpleXML*>(data)->startNamespaceDecl(prefix, uri);
}

void __fastcall OnEndNamespaceDecl(void* data, const char* prefix)
{
    static_cast<SimpleXML*>(data)->endNamespaceDecl(prefix);
}

void __fastcall OnCharacterData(void* data, const char* text, int length)
{
    static_cast<SimpleXML*>(data)->characterData(text, length);
}

void __fastcall OnProcessingInstruction(void* data, const char* target, const char* text)
{
    static_cast<SimpleXML*>(data)->processingInstruction(target, text);
}

void __fastcall OnDefault(void* data, const char* text, int length)
{
    static_cast<SimpleXML*>(data)->defaultHandler(text, length);
}

int __fastcall OnNotStandalone(void* data)
{
    return static_cast<SimpleXML*>(data)->notStandalone();
}

void __fastcall OnUnparsedEntityDecl(void* data, const char* name, const char* base,
    const char* systemId, const char* publicId, const char* notation)
{
    static_cast<SimpleXML*>(data)->unparsedEntityDecl(name, base, systemId, publicId, notation);
}

void __fastcall OnNotationDecl(void* data, const char* name, const char* base,
    const char* systemId, const char* publicId)
{
    static_cast<SimpleXML*>(data)->notationDecl(name, base, systemId, publicId);
}

void SimpleXML::startElement(const char*, const char**)
{
}

void SimpleXML::endElement(const char*)
{
}

void SimpleXML::startNamespaceDecl(const char*, const char*)
{
}

void SimpleXML::endNamespaceDecl(const char*)
{
}

void SimpleXML::characterData(const char*, int)
{
}

void SimpleXML::processingInstruction(const char*, const char*)
{
}

void SimpleXML::defaultHandler(const char*, int)
{
}

int SimpleXML::notStandalone()
{
    return 0;
}

void SimpleXML::unparsedEntityDecl(const char*, const char*, const char*, const char*, const char*)
{
}

void SimpleXML::notationDecl(const char*, const char*, const char*, const char*)
{
}

const char* SimpleXML::GetAttr(const char** atts, const char* name)
{
    for (int i = 0; atts[i]; i += 2)
        if (!strcmp(atts[i], name))
            return atts[i + 1];
    return 0;
}

int SimpleXML::XML_Parse(char* buffer, int length, int isFinal)
{
    return ::XML_Parse(m_parser, buffer, length, isFinal);
}

int SimpleXML::XML_GetErrorCode()
{
    return ::XML_GetErrorCode(m_parser);
}

unsigned long SimpleXML::XML_GetCurrentLineNumber()
{
    return ::XML_GetCurrentLineNumber(m_parser);
}

void SimpleXML::ResetParser()
{
    if (m_parser)
        XML_ParserFree(m_parser);
    m_parser = XML_ParserCreate(0, GlacierMalloc, GlacierRealloc, GlacierFree);
    XML_SetUserData(m_parser, this);
    XML_SetElementHandler(m_parser, OnStartElement, OnEndElement);
    XML_SetCharacterDataHandler(m_parser, OnCharacterData);
    XML_SetProcessingInstructionHandler(m_parser, OnProcessingInstruction);
    XML_SetDefaultHandler(m_parser, OnDefault);
    XML_SetUnparsedEntityDeclHandler(m_parser, OnUnparsedEntityDecl);
    XML_SetNotationDeclHandler(m_parser, OnNotationDecl);
    XML_SetNotStandaloneHandler(m_parser, OnNotStandalone);
    XML_SetNamespaceDeclHandler(m_parser, OnStartNamespaceDecl, OnEndNamespaceDecl);
}
