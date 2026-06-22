#include "StringTable.h"
#include "Atoms.h"

std::shared_ptr<StringOperand> StringTable::add(const std::string& name) {
    for (size_t i = 0; i < _strings.size(); ++i)
        if (_strings[i] == name)
            return std::make_shared<StringOperand>(this, (int)i);
    _strings.push_back(name);
    return std::make_shared<StringOperand>(this, (int)_strings.size() - 1);
}

std::ostream& operator<<(std::ostream& out, const StringTable& table) {
    out << "STRING TABLE\n";
    for (size_t i = 0; i < table._strings.size(); ++i)
        out << i << " " << table._strings[i] << "\n";
    return out;
}
void StringTable::generateStrings(std::ostream& stream) const {
    for (size_t i = 0; i < _strings.size(); ++i) {
        stream << "str" << i << ": DB '" << _strings[i] << "', 0\n";
    }
}