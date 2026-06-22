#ifndef STRINGTABLE_H
#define STRINGTABLE_H

#include <vector>
#include <string>
#include <memory>
#include <iostream>

class StringOperand;

class StringTable {
protected:
    std::vector<std::string> _strings;
public:
    const std::string& operator[](int index) const { return _strings[index]; }
    std::shared_ptr<StringOperand> add(const std::string& name);
    void generateStrings(std::ostream& stream) const;
    friend std::ostream& operator<<(std::ostream& out, const StringTable& table);
};

#endif