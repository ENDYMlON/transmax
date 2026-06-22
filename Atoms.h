#ifndef ATOMS_H
#define ATOMS_H

#include <string>
#include <memory>
#include <vector>
#include <iostream>
#include "SymbolTable.h"   // для Scope и SymbolTable

class StringTable;

// ---- Операнды ----
class Operand {
public:
    virtual ~Operand() = default;
    virtual std::string toString() const = 0;
};

class RValue : public Operand {
public:
    virtual void load(std::ostream& stream) const = 0;
};

class MemoryOperand : public RValue {
protected:
    SymbolTable* _symTable;
    int _index;
public:
    MemoryOperand(SymbolTable* symTable, int index) : _symTable(symTable), _index(index) {}
    std::string toString() const override;
    int getIndex() const { return _index; }
    SymbolTable* getSymTable() const { return _symTable; }   // добавлен публичный доступ
    void load(std::ostream& stream) const override;
    void save(std::ostream& stream) const;
};

class NumberOperand : public RValue {
protected:
    int _value;
public:
    NumberOperand(int value) : _value(value) {}
    std::string toString() const override;
    void load(std::ostream& stream) const override;
};

class StringOperand : public RValue {
protected:
    StringTable* _strTable;
    int _index;
public:
    StringOperand(StringTable* strTable, int index) : _strTable(strTable), _index(index) {}
    std::string toString() const override;
    int getIndex() const { return _index; }
    void load(std::ostream& stream) const override;
};

class LabelOperand : public Operand {
protected:
    int _labelNum;
public:
    LabelOperand(int labelNum) : _labelNum(labelNum) {}
    std::string toString() const override;
};

// ---- Атомы ----
class Atom {
public:
    virtual ~Atom() = default;
    virtual std::string toString() const = 0;
    virtual void generate(std::ostream& stream) const = 0;
};

class BinaryOpAtom : public Atom {
protected:
    std::string _name;
    std::shared_ptr<Operand> _left;
    std::shared_ptr<Operand> _right;
    std::shared_ptr<MemoryOperand> _result;
public:
    BinaryOpAtom(const std::string& name, std::shared_ptr<Operand> left,
                 std::shared_ptr<Operand> right, std::shared_ptr<MemoryOperand> result)
        : _name(name), _left(left), _right(right), _result(result) {}
    std::string toString() const override;
    void generate(std::ostream& stream) const override;
    virtual void generateOperation(std::ostream& stream) const = 0;
};

class SimpleBinaryOpAtom : public BinaryOpAtom {
public:
    SimpleBinaryOpAtom(const std::string& name, std::shared_ptr<Operand> left,
                       std::shared_ptr<Operand> right, std::shared_ptr<MemoryOperand> result)
        : BinaryOpAtom(name, left, right, result) {}
    void generateOperation(std::ostream& stream) const override;
};

class FnBinaryOpAtom : public BinaryOpAtom {
public:
    FnBinaryOpAtom(const std::string& name, std::shared_ptr<Operand> left,
                   std::shared_ptr<Operand> right, std::shared_ptr<MemoryOperand> result)
        : BinaryOpAtom(name, left, right, result) {}
    void generateOperation(std::ostream& stream) const override;
};

class UnaryOpAtom : public Atom {
protected:
    std::string _name;
    std::shared_ptr<Operand> _operand;
    std::shared_ptr<MemoryOperand> _result;
public:
    UnaryOpAtom(const std::string& name, std::shared_ptr<Operand> operand,
                std::shared_ptr<MemoryOperand> result)
        : _name(name), _operand(operand), _result(result) {}
    std::string toString() const override;
    void generate(std::ostream& stream) const override;
};

class ConditionalJumpAtom : public Atom {
protected:
    std::string _name;
    std::shared_ptr<Operand> _left;
    std::shared_ptr<Operand> _right;
    std::shared_ptr<LabelOperand> _label;
public:
    ConditionalJumpAtom(const std::string& name, std::shared_ptr<Operand> left,
                        std::shared_ptr<Operand> right, std::shared_ptr<LabelOperand> label)
        : _name(name), _left(left), _right(right), _label(label) {}
    std::string toString() const override;
    void generate(std::ostream& stream) const override;
    virtual void generateJumpCondition(std::ostream& stream) const = 0;
};

class SimpleJumpAtom : public ConditionalJumpAtom {
public:
    SimpleJumpAtom(const std::string& name, std::shared_ptr<Operand> left,
                   std::shared_ptr<Operand> right, std::shared_ptr<LabelOperand> label)
        : ConditionalJumpAtom(name, left, right, label) {}
    void generateJumpCondition(std::ostream& stream) const override;
};

class ComplexJumpAtom : public ConditionalJumpAtom {
public:
    ComplexJumpAtom(const std::string& name, std::shared_ptr<Operand> left,
                    std::shared_ptr<Operand> right, std::shared_ptr<LabelOperand> label)
        : ConditionalJumpAtom(name, left, right, label) {}
    void generateJumpCondition(std::ostream& stream) const override;
};

class CompareAtom : public Atom {
protected:
    std::string _name;
    std::shared_ptr<Operand> _left;
    std::shared_ptr<Operand> _right;
    std::shared_ptr<MemoryOperand> _result;
    static int _labelCounter;
public:
    CompareAtom(const std::string& name, std::shared_ptr<Operand> left,
                std::shared_ptr<Operand> right, std::shared_ptr<MemoryOperand> result)
        : _name(name), _left(left), _right(right), _result(result) {}
    std::string toString() const override;
    void generate(std::ostream& stream) const override;
};

class JumpAtom : public Atom {
protected:
    std::shared_ptr<LabelOperand> _label;
public:
    JumpAtom(std::shared_ptr<LabelOperand> label) : _label(label) {}
    std::string toString() const override;
    void generate(std::ostream& stream) const override;
};

class LabelAtom : public Atom {
protected:
    std::shared_ptr<LabelOperand> _label;
public:
    LabelAtom(std::shared_ptr<LabelOperand> label) : _label(label) {}
    std::string toString() const override;
    void generate(std::ostream& stream) const override;
};

class CallAtom : public Atom {
protected:
    std::shared_ptr<MemoryOperand> _func;
    std::shared_ptr<MemoryOperand> _result;
public:
    CallAtom(std::shared_ptr<MemoryOperand> func, std::shared_ptr<MemoryOperand> result)
        : _func(func), _result(result) {}
    std::string toString() const override;
    void generate(std::ostream& stream) const override;
};

class RetAtom : public Atom {
protected:
    std::shared_ptr<RValue> _value;
    Scope _scope;          // область видимости функции
    int _m;                // количество локальных переменных
public:
    RetAtom(std::shared_ptr<RValue> value, Scope scope, int m)
        : _value(value), _scope(scope), _m(m) {}
    std::string toString() const override;
    void generate(std::ostream& stream) const override;
};

class ParamAtom : public Atom {
protected:
    std::shared_ptr<RValue> _value;
public:
    ParamAtom(std::shared_ptr<RValue> value) : _value(value) {}
    std::string toString() const override;
    void generate(std::ostream& stream) const override;
};

#endif