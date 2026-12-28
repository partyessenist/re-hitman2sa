#ifndef REH2_SIMPLEXML_H
#define REH2_SIMPLEXML_H

#include "third_party/xmlparse/xmlparse.h"

// Windows wraps the bundled parser. The PS2 implementation instead scans
// a mutable buffer. Only XML_Parse, GetAttr and the two element callbacks
// have corresponding names in the PS2 symbols.
class SimpleXML {
public:
    explicit SimpleXML(bool initialize);
    virtual ~SimpleXML();

    virtual void startElement(const char*, const char**);
    virtual void endElement(const char*);
    virtual void characterData(const char*, int);
    virtual void processingInstruction(const char*, const char*);
    virtual void defaultHandler(const char*, int);
    virtual int notStandalone();
    virtual void unparsedEntityDecl(const char*, const char*, const char*, const char*, const char*);
    virtual void notationDecl(const char*, const char*, const char*, const char*);
    virtual void startNamespaceDecl(const char*, const char*);
    virtual void endNamespaceDecl(const char*);

    const char* GetAttr(const char** atts, const char* name);
    int XML_Parse(char* buffer, int length, int isFinal);
    int XML_GetErrorCode();
    unsigned long XML_GetCurrentLineNumber();
    void ResetParser();

private:
    XML_Parser m_parser;
};

#endif
