#ifndef SYMBOLTABLE_H
#define SYMBOLTABLE_H

#include <vector>
#include <string>
#include <memory>
#include <iostream>
#include <map>

class MemoryOperand;

typedef int Scope;
const Scope GlobalScope = -1;

class SymbolTable {
public:
    enum class RecordKind { unknown, var, func };
    enum class RecordType { unknown, integer, chr };

    struct TableRecord {
        std::string _name;
        RecordKind _kind = RecordKind::unknown;
        RecordType _type = RecordType::unknown;
        int _len = -1;
        int _init = 0;
        Scope _scope = GlobalScope;
        int _offset = -1;
    };

protected:
    std::vector<TableRecord> _records;
    int _tempCounter = 0;
    std::map<Scope, int> _paramCounts;

public:
    // Добавление и поиск
    std::shared_ptr<MemoryOperand> addVar(const std::string& name, Scope scope,
                                          RecordType type, int init = 0);
    std::shared_ptr<MemoryOperand> addFunc(const std::string& name,
                                           RecordType type, int len);
    std::shared_ptr<MemoryOperand> checkVar(Scope scope, const std::string& name);
    std::shared_ptr<MemoryOperand> checkFunc(const std::string& name, int len);
    std::shared_ptr<MemoryOperand> alloc(Scope scope);
    std::shared_ptr<MemoryOperand> addParam(const std::string& name, Scope scope,
                                            RecordType type, int init = 0);

    const TableRecord& operator[](int index) const { return _records[index]; }
    auto begin() const { return _records.begin(); }
    auto end() const { return _records.end(); }

    // Новые методы для генерации кода
    int getM(Scope scope) const;
    void calculateOffset();
    std::vector<std::string> functionNames() const;
    void generateGlobals(std::ostream& stream) const;

    int getParamCount(Scope scope) const {
        auto it = _paramCounts.find(scope);
        return it == _paramCounts.end() ? 0 : it->second;
    }
    void setParamCount(Scope scope, int count) { _paramCounts[scope] = count; }

    friend std::ostream& operator<<(std::ostream& out, const SymbolTable& table);
};

#endif