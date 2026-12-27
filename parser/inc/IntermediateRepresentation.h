//
// Created by tooka on 26/12/2026.
//

#ifndef NTR_TOOLCHAIN_IR_H
#define NTR_TOOLCHAIN_IR_H

#include <cstddef>

#include "Node.h"

//this file contains all of the classes for the Intermediate Representation (IR)

class IntermediateInstruction;
class Const;
class Load;
class Store;
class Binary;
class Unary;
class Label;
class Jump;
class Branch;
class BranchZero;
class CallIR;
class Return;




class IntermediateInstruction {
public:

    ~IntermediateInstruction() = default;

};

class Const : public IntermediateInstruction {
public:
    size_t destinationReg;
    int value; // 1/0 for bool, 32bit signed for value

    Const(size_t destinationReg,int value)
    : destinationReg(destinationReg), value(value) {}
};

class Load : public IntermediateInstruction {
public:
    size_t destinationReg;
    std::variant<VarDeclarationStatement*, std::string> VariableKey;

    Load(size_t destinationReg, std::variant<VarDeclarationStatement*, std::string> variableKey)
    : destinationReg(destinationReg), VariableKey(variableKey) {}
};

class Store : public IntermediateInstruction {
public:
    std::variant<VarDeclarationStatement*, std::string> VariableKey;
    size_t sourceReg;

    Store(std::variant<VarDeclarationStatement*, std::string> variableKey, size_t sourceReg)
    : VariableKey(variableKey), sourceReg(sourceReg) {}
};

class Binary : public IntermediateInstruction {
public:
    BinaryOperator binaryOp;
    size_t destinationReg;
    size_t leftOperandReg;
    size_t rightOperandReg;

    Binary(BinaryOperator binaryOp, size_t destinationReg, size_t leftOperandReg, size_t rightOperandReg)
    : binaryOp(binaryOp), destinationReg(destinationReg),leftOperandReg(leftOperandReg), rightOperandReg(rightOperandReg) {}
};

class Unary : public IntermediateInstruction {
public:
    UnaryOperator unaryOp;
    size_t destinationReg;
    size_t operandReg;
    Unary(UnaryOperator unaryOp, size_t destinationReg, size_t operandReg)
    : unaryOp(unaryOp), destinationReg(destinationReg), operandReg(operandReg) {}
};

class Label : public IntermediateInstruction {
public:
    size_t label; //uses a different increment from regs

    explicit Label(size_t label)
    : label(label) {}
};

class Jump : public IntermediateInstruction {
public:
    size_t target; //uses a different increment from regs

    explicit Jump(size_t target)
    : target(target) {}
};

class Branch : public IntermediateInstruction {
public:
    BinaryOperator comparison; //uses BinaryOperator, limit to only comparators
    size_t leftOperandReg;
    size_t rightOperandReg;
    size_t target; //uses a different increment from regs

    Branch (BinaryOperator comparison, size_t leftOperandReg, size_t rightOperandReg, size_t target)
    : comparison(comparison), leftOperandReg(leftOperandReg), rightOperandReg(rightOperandReg), target(target) {}
};

class BranchZero : public IntermediateInstruction {
public:
    size_t sourceReg;
    size_t target; //uses a different increment from regs
    BranchZero (BinaryOperator comparison, size_t sourceReg, size_t target)
    : sourceReg(sourceReg), target(target) {}
};

class CallIR : public IntermediateInstruction {
public:
    Function* function; //function name found here
    std::vector<size_t> argRegs; //stores
    size_t destinationReg = 0; //optional, virtual regs start at v1, so v0 means doesn't exist
    CallIR(Function* function, std::vector<size_t> argRegs, size_t destinationReg)
    : function(function), argRegs(std::move(argRegs)), destinationReg(destinationReg) {}
};

class Return : public IntermediateInstruction {
public:
    size_t sourceReg = 0; //optional, virtual regs start at v1, so v0 means doesn't exist
    Return(size_t sourceReg)
    : sourceReg(sourceReg) {}

    Return() = default;
};




// Intermediate representations of Program and Function, to keep seperate from the original AST

class IRFunction {
public:
    std::string functionName;
    std::vector<Param> parameters;
    std::vector<std::unique_ptr<IntermediateInstruction>> instructions;

    IRFunction(std::string functionName, std::vector<Param> parameters)
    : functionName(std::move(functionName)), parameters(std::move(parameters)) {} ;
};

class IRProgram {
public:
    std::vector<std::unique_ptr<IRFunction>> IRFunctions;

    IRProgram() = default;


};




#endif //NTR_TOOLCHAIN_IR_H