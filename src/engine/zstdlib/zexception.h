#ifndef REH2_ZEXCEPTION_H
#define REH2_ZEXCEPTION_H

class ZException
{
public:
    ZException(char* category, char* message) : m_category(category), m_message(message) {}
    char* m_category;
    char* m_message;
};

#endif
