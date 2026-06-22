#include "Atoms.h"
#include "StringTable.h"
#include "SymbolTable.h"
#include <sstream>

// ---- MemoryOperand ----
std::string MemoryOperand::toString() const {
    return std::to_string(_index);
}

void MemoryOperand::load(std::ostream& stream) const {
    const auto& rec = (*_symTable)[_index];
    if (rec._scope == GlobalScope) {
        stream << "    LXI H, " << rec._name << "\n";
    } else {
        stream << "    LXI H, " << rec._offset << "\n";
        stream << "    DAD SP\n";
    }
    stream << "    MOV A, M\n";
}

void MemoryOperand::save(std::ostream& stream) const {
    const auto& rec = (*_symTable)[_index];
    if (rec._scope == GlobalScope) {
        stream << "    LXI H, " << rec._name << "\n";
    } else {
        stream << "    LXI H, " << rec._offset << "\n";
        stream << "    DAD SP\n";
    }
    stream << "    MOV M, A\n";
}

// ---- NumberOperand ----
std::string NumberOperand::toString() const {
    return "'" + std::to_string(_value) + "'";
}

void NumberOperand::load(std::ostream& stream) const {
    stream << "    MVI A, " << _value << "\n";
}

// ---- StringOperand ----
std::string StringOperand::toString() const {
    return std::to_string(_index);
}

void StringOperand::load(std::ostream& stream) const {
    stream << "    LXI H, str" << _index << "\n";
}

// ---- LabelOperand ----
std::string LabelOperand::toString() const {
    return "L" + std::to_string(_labelNum);
}

// ---- BinaryOpAtom ----
std::string BinaryOpAtom::toString() const {
    return "(" + _name + ", " + _left->toString() + ", " + _right->toString() + ", " + _result->toString() + ")";
}

void BinaryOpAtom::generate(std::ostream& stream) const {
    stream << "; " << toString() << "\n";
    auto rightR = std::dynamic_pointer_cast<RValue>(_right);
    if (rightR) rightR->load(stream);
    stream << "    MOV B, A\n";
    auto leftR = std::dynamic_pointer_cast<RValue>(_left);
    if (leftR) leftR->load(stream);
    generateOperation(stream);
    _result->save(stream);
}

void SimpleBinaryOpAtom::generateOperation(std::ostream& stream) const {
    if (_name == "ADD") stream << "    ADD B\n";
    else if (_name == "SUB") stream << "    SUB B\n";
    else if (_name == "AND") stream << "    ANA B\n";
    else if (_name == "OR")  stream << "    ORA B\n";
    else stream << "    " << _name << " B\n";
}

void FnBinaryOpAtom::generateOperation(std::ostream& stream) const {
    if (_name == "MUL") stream << "    CALL @MULT\n";
    else if (_name == "DIV") stream << "    CALL @DIV\n";
    else stream << "    CALL @" << _name << "\n";
}

// ---- UnaryOpAtom ----
std::string UnaryOpAtom::toString() const {
    std::string operandStr = _operand ? _operand->toString() : "";
    std::string resultStr = _result ? _result->toString() : "";
    return "(" + _name + ", " + operandStr + ", " + resultStr + ")";
}

void UnaryOpAtom::generate(std::ostream& stream) const {
    stream << "; " << toString() << "\n";
    if (_name == "MOV") {
        auto rval = std::dynamic_pointer_cast<RValue>(_operand);
        if (rval) rval->load(stream);
        _result->save(stream);
    } else if (_name == "NEG") {
        auto rval = std::dynamic_pointer_cast<RValue>(_operand);
        if (rval) rval->load(stream);
        stream << "    CMA\n";
        stream << "    INR A\n";
        _result->save(stream);
    } else if (_name == "NOT") {
        auto rval = std::dynamic_pointer_cast<RValue>(_operand);
        if (rval) rval->load(stream);
        stream << "    CMA\n";
        _result->save(stream);
    } else if (_name == "IN") {
        stream << "    IN 0\n";
        _result->save(stream);
    } else if (_name == "OUT") {
        auto strOp = std::dynamic_pointer_cast<StringOperand>(_operand);
        if (strOp) {
            stream << "    LXI H, str" << strOp->getIndex() << "\n";
            stream << "    CALL @PRINT\n";
        }
    }
}

// ---- ConditionalJumpAtom ----
std::string ConditionalJumpAtom::toString() const {
    return "(" + _name + ", " + _left->toString() + ", " + _right->toString() + ", " + _label->toString() + ")";
}

void ConditionalJumpAtom::generate(std::ostream& stream) const {
    stream << "; " << toString() << "\n";
    auto rightR = std::dynamic_pointer_cast<RValue>(_right);
    if (rightR) rightR->load(stream);
    stream << "    MOV B, A\n";
    auto leftR = std::dynamic_pointer_cast<RValue>(_left);
    if (leftR) leftR->load(stream);
    stream << "    CMP B\n";
    generateJumpCondition(stream);
}

void SimpleJumpAtom::generateJumpCondition(std::ostream& stream) const {
    if (_name == "EQ") {
        stream << "    JZ " << _label->toString() << "\n";
    } else if (_name == "NE") {
        stream << "    JNZ " << _label->toString() << "\n";
    } else if (_name == "LT") {
        stream << "    JC " << _label->toString() << "\n";
    } else if (_name == "GT") {
        stream << "    JZ skip_gt_" << _label->toString() << "\n";
        stream << "    JNC " << _label->toString() << "\n";
        stream << "skip_gt_" << _label->toString() << ":\n";
    }
}

void ComplexJumpAtom::generateJumpCondition(std::ostream& stream) const {
    if (_name == "GE") {
        stream << "    JNC " << _label->toString() << "\n";
    } else if (_name == "LE") {
        stream << "    JC " << _label->toString() << "\n";
        stream << "    JZ " << _label->toString() << "\n";
    }
}

// ---- CompareAtom ----
int CompareAtom::_labelCounter = 0;

std::string CompareAtom::toString() const {
    return "(" + _name + ", " + _left->toString() + ", " + _right->toString() + ", " + _result->toString() + ")";
}

void CompareAtom::generate(std::ostream& stream) const {
    stream << "; " << toString() << "\n";
    auto rightR = std::dynamic_pointer_cast<RValue>(_right);
    auto leftR = std::dynamic_pointer_cast<RValue>(_left);
    rightR->load(stream);
    stream << "    MOV B, A\n";
    leftR->load(stream);
    stream << "    CMP B\n";

    int id = _labelCounter++;
    std::string trueLabel = "cmp_true_" + std::to_string(id);
    std::string endLabel = "cmp_end_" + std::to_string(id);

    if (_name == "EQ") {
        stream << "    JZ " << trueLabel << "\n";
    } else if (_name == "NE") {
        stream << "    JNZ " << trueLabel << "\n";
    } else if (_name == "LT") {
        stream << "    JC " << trueLabel << "\n";
    } else if (_name == "GT") {
        stream << "    JZ skip_gt_cmp_" << id << "\n";
        stream << "    JNC " << trueLabel << "\n";
        stream << "skip_gt_cmp_" << id << ":\n";
    } else if (_name == "GE") {
        stream << "    JNC " << trueLabel << "\n";
    } else if (_name == "LE") {
        stream << "    JC " << trueLabel << "\n";
        stream << "    JZ " << trueLabel << "\n";
    }
    stream << "    MVI A, 0\n";
    stream << "    JMP " << endLabel << "\n";
    stream << trueLabel << ":\n";
    stream << "    MVI A, 1\n";
    stream << endLabel << ":\n";
    _result->save(stream);
}

// ---- JumpAtom ----
std::string JumpAtom::toString() const {
    return "(JMP, , , " + _label->toString() + ")";
}

void JumpAtom::generate(std::ostream& stream) const {
    stream << "; " << toString() << "\n";
    stream << "    JMP " << _label->toString() << "\n";
}

// ---- LabelAtom ----
std::string LabelAtom::toString() const {
    return "(LBL, , , " + _label->toString() + ")";
}

void LabelAtom::generate(std::ostream& stream) const {
    stream << _label->toString() << ":\n";
}

// ---- CallAtom ----
std::string CallAtom::toString() const {
    return "(CALL, " + _func->toString() + ", , " + _result->toString() + ")";
}

void CallAtom::generate(std::ostream& stream) const {
    stream << "; " << toString() << "\n";
    const auto& rec = (*_func->getSymTable())[_func->getIndex()];
    stream << "    CALL " << rec._name << "\n";
    _result->save(stream);
}

// ---- RetAtom ----
std::string RetAtom::toString() const {
    return "(RET, , , " + (_value ? _value->toString() : "") + ")";
}

void RetAtom::generate(std::ostream& stream) const {
    stream << "; " << toString() << "\n";
    if (_value) {
        auto rval = std::dynamic_pointer_cast<RValue>(_value);
        if (rval) rval->load(stream);
    }
    if (_m > 0) {
        stream << "    LXI H, " << (2 * _m) << "\n";
        stream << "    DAD SP\n";
        stream << "    SPHL\n";
    }
    stream << "    RET\n";
}

// ---- ParamAtom ----
std::string ParamAtom::toString() const {
    return "(PARAM, , , " + (_value ? _value->toString() : "") + ")";
}

void ParamAtom::generate(std::ostream& stream) const {
    stream << "; " << toString() << "\n";
    auto rval = std::dynamic_pointer_cast<RValue>(_value);
    if (rval) rval->load(stream);
    stream << "    MOV B, A\n";
    stream << "    MVI C, 0\n";
    stream << "    PUSH B\n";
}