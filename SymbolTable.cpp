#include "SymbolTable.h"
#include "Atoms.h"

std::shared_ptr<MemoryOperand> SymbolTable::addVar(const std::string& name,
                                                   Scope scope,
                                                   RecordType type,
                                                   int init)
{
    for (const auto& rec : _records)
        if (rec._name == name && rec._scope == scope)
            return nullptr;
    TableRecord rec;
    rec._name = name;
    rec._kind = RecordKind::var;
    rec._type = type;
    rec._init = init;
    rec._scope = scope;
    _records.push_back(rec);
    return std::make_shared<MemoryOperand>(this, (int)_records.size() - 1);
}

std::shared_ptr<MemoryOperand> SymbolTable::addFunc(const std::string& name,
                                                    RecordType type,
                                                    int len)
{
    for (const auto& rec : _records)
        if (rec._name == name && rec._scope == GlobalScope)
            return nullptr;
    TableRecord rec;
    rec._name = name;
    rec._kind = RecordKind::func;
    rec._type = type;
    rec._len = len;
    rec._scope = GlobalScope;
    _records.push_back(rec);
    return std::make_shared<MemoryOperand>(this, (int)_records.size() - 1);
}

std::shared_ptr<MemoryOperand> SymbolTable::checkVar(Scope scope,
                                                     const std::string& name)
{
    // Сначала в текущей области
    for (size_t i = 0; i < _records.size(); ++i) {
        const auto& rec = _records[i];
        if (rec._name == name && rec._scope == scope) {
            if (rec._kind == RecordKind::var)
                return std::make_shared<MemoryOperand>(this, (int)i);
            else
                return nullptr;
        }
    }
    // Затем в глобальной, если не глобальная
    if (scope != GlobalScope) {
        for (size_t i = 0; i < _records.size(); ++i) {
            const auto& rec = _records[i];
            if (rec._name == name && rec._scope == GlobalScope) {
                if (rec._kind == RecordKind::var)
                    return std::make_shared<MemoryOperand>(this, (int)i);
                else
                    return nullptr;
            }
        }
    }
    return nullptr;
}

std::shared_ptr<MemoryOperand> SymbolTable::checkFunc(const std::string& name,
                                                      int len)
{
    for (size_t i = 0; i < _records.size(); ++i) {
        const auto& rec = _records[i];
        if (rec._name == name && rec._scope == GlobalScope) {
            if (rec._kind == RecordKind::func && rec._len == len)
                return std::make_shared<MemoryOperand>(this, (int)i);
            else
                return nullptr;
        }
    }
    return nullptr;
}

std::shared_ptr<MemoryOperand> SymbolTable::alloc(Scope scope)
{
    ++_tempCounter;
    std::string name = "[tmp" + std::to_string(_tempCounter) + "]";
    return addVar(name, scope, RecordType::integer, 0);
}

std::ostream& operator<<(std::ostream& out, const SymbolTable& table)
{
    out << "SYMBOL TABLE\n";
    out << "codename\tkind\ttype\tlen\tinit\tscope\toffset\n";
    for (size_t i = 0; i < table._records.size(); ++i) {
        const auto& rec = table._records[i];
        out << i << "\t" << rec._name << "\t";
        out << (rec._kind == SymbolTable::RecordKind::var ? "var" : "func") << "\t";
        out << (rec._type == SymbolTable::RecordType::integer ? "int" : "chr") << "\t";
        out << rec._len << "\t" << rec._init << "\t" << rec._scope << "\t" << rec._offset << "\n";
    }
    return out;
}
std::shared_ptr<MemoryOperand> SymbolTable::addParam(const std::string& name,
    Scope scope,
    RecordType type,
    int init) {
    auto op = addVar(name, scope, type, init);
    if (op) {
        _paramCounts[scope]++;
    }
    return op;
}

int SymbolTable::getM(Scope scope) const {
    int total = 0;
    for (const auto& rec : _records) {
        if (rec._kind == RecordKind::var && rec._scope == scope)
            total++;
    }
    int n = getParamCount(scope);
    return total - n;
}

void SymbolTable::calculateOffset() {
    std::map<Scope, std::vector<int>> scopeVars;
    for (size_t i = 0; i < _records.size(); ++i) {
        const auto& rec = _records[i];
        if (rec._kind == RecordKind::var && rec._scope != GlobalScope) {
            scopeVars[rec._scope].push_back(i);
        }
    }
    for (auto& pair : scopeVars) {
        Scope scope = pair.first;
        auto& indices = pair.second;
        int n = getParamCount(scope);
        int m = getM(scope);
        for (size_t idx = 0; idx < indices.size(); ++idx) {
            int i = idx + 1; // 1‑based
            int offset;
            if (i <= n) {
                offset = 2 * (m + n + 1 - i);
            }
            else {
                offset = 2 * (m + n - i);
            }
            _records[indices[idx]]._offset = offset;
        }
    }
}

std::vector<std::string> SymbolTable::functionNames() const {
    std::vector<std::string> names;
    for (const auto& rec : _records) {
        if (rec._kind == RecordKind::func)
            names.push_back(rec._name);
    }
    return names;
}

void SymbolTable::generateGlobals(std::ostream& stream) const {
    for (const auto& rec : _records) {
        if (rec._kind == RecordKind::var && rec._scope == GlobalScope) {
            stream << rec._name << ": DB " << rec._init << "\n";
        }
    }
}