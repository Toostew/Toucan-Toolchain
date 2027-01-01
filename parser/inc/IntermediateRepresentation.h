//
// Created by tooka on 26/12/2026.
//

#ifndef NTR_TOOLCHAIN_IR_H
#define NTR_TOOLCHAIN_IR_H


#include <map>
#include <optional>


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
class IRFunction;
class IRProgram;

typedef struct {
    size_t virtualReg; //for use later in vector
    size_t start; //first appearance in order
    size_t end; //last appearance
} VirtualRegOrderMD; //used in virtualRegOrdering vector

typedef struct {
    bool isSpill;
    size_t tempReg; //actual reg range t0-t4, or if not possible, spill label number
} TempRegMapMD; //used in tempRegMap map

typedef struct { //TODO: consolidate these structs so they're much less confusing
    size_t virtualReg; //for use later in vector
    size_t tempReg; //actual reg range t0-t4
    size_t start; //first appearance in order
    size_t end; //last appearance
} ActiveRegMD;




void printLR(bool label, size_t no);

class IRVisitor {
public:
    virtual void visit(Const &c) = 0;
    virtual void visit(Load &load) = 0;
    virtual void visit(Store &store) = 0;
    virtual void visit(Binary &binary) = 0;
    virtual void visit(Unary &unary) = 0;
    virtual void visit(Label &label) = 0;
    virtual void visit(Jump &jump) = 0;
    virtual void visit(Branch &branch) = 0;
    virtual void visit(BranchZero &branchZero) = 0;
    virtual void visit(CallIR &callIR) = 0;
    virtual void visit(Return &r) = 0;




    virtual ~IRVisitor() = default;
};


class IRPrintVisitor : public IRVisitor {
public:

    int indent = 0;
    int currLine = 0;

    void printIR(IRFunction &irFunction);
    void printLinNum();
    void printIndent();

    void visit(Const &c) override;
    void visit(Load &load) override;
    void visit(Store &store) override;
    void visit(Binary &binary) override;
    void visit(Unary &unary) override;
    void visit(Label &label) override;
    void visit(Jump &jump) override;
    void visit(Branch &branch) override;
    void visit(BranchZero &branchZero) override;
    void visit(CallIR &callIR) override;
    void visit(Return &r) override;
};

class IRRegisterAllocatorVisitor : public IRVisitor {
public:

    std::vector<std::optional<VirtualRegOrderMD>> virtualRegOrder; //TODO: rename for better clarity against IRFunctions::virtualRegOrder
    size_t currLine = 0;
    std::vector<size_t> callRegLines;

    void allocateRegisters(IRProgram &irProgram);
    void addRegEntry(size_t reg);
    void regTempMapping(IRFunction &irFunction);
    void setStackFrameSizes(IRProgram &ipProgram);
    void printStackFrame(IRFunction &irFunction);


    void printTempRegAppearance(IRFunction &irFunction);
    void printRegAppearance(IRFunction &irFunction);
    void printClobbers(IRFunction &irFunction);


    void visit(Const &c) override;
    void visit(Load &load) override;
    void visit(Store &store) override;
    void visit(Binary &binary) override;
    void visit(Unary &unary) override;
    void visit(Label &label) override;
    void visit(Jump &jump) override;
    void visit(Branch &branch) override;
    void visit(BranchZero &branchZero) override;
    void visit(CallIR &callIR) override;
    void visit(Return &r) override;


};

class EmitterVisitor : public IRVisitor {
public:

    std::vector<std::string> finalInstructions; //these are the final, processed instructions for print or file emit
    IRFunction *currIRFunction; //ref to current IRFunction
    size_t currLine = 0;

    void emitInstructions(IRProgram &irProgram);
    void addInstruction(std::string instruction);
    void addPrologue(IRFunction &irFunction);
    void addEpilogue(IRFunction &irFunction);

    std::string getOperandReg(size_t vReg, size_t spillReg); //virtualReg and the spillReg to use incase of spill
    std::string getDestination(size_t vReg); //only needs virtualReg, since there's only one destReg there's no need for multiple regs being tied
    void saveSpill(size_t vReg); //if getDestination was a spill, save back to stack.
    size_t getVariableOffset(std::variant<VarDeclarationStatement*, std::string> var);

    void visit(Const &c) override;
    void visit(Load &load) override;
    void visit(Store &store) override;
    void visit(Binary &binary) override;
    void visit(Unary &unary) override;
    void visit(Label &label) override;
    void visit(Jump &jump) override;
    void visit(Branch &branch) override;
    void visit(BranchZero &branchZero) override;
    void visit(CallIR &callIR) override;
    void visit(Return &r) override;
};


class IntermediateInstruction {
public:

    virtual ~IntermediateInstruction() = default;

    virtual void accept(IRVisitor &visitor) = 0;
};

class Const : public IntermediateInstruction {
public:
    size_t destinationReg;
    int value; // 1/0 for bool, 32bit signed for value

    Const(size_t destinationReg,int value)
    : destinationReg(destinationReg), value(value) {}

    void accept(IRVisitor &visitor) override { visitor.visit(*this); };
};

class Load : public IntermediateInstruction {
public:
    size_t destinationReg;
    std::variant<VarDeclarationStatement*, std::string> VariableKey;

    Load(size_t destinationReg, std::variant<VarDeclarationStatement*, std::string> variableKey)
    : destinationReg(destinationReg), VariableKey(variableKey) {}

    void accept(IRVisitor &visitor) override { visitor.visit(*this); };
};

class Store : public IntermediateInstruction {
public:
    std::variant<VarDeclarationStatement*, std::string> VariableKey;
    size_t sourceReg;

    Store(std::variant<VarDeclarationStatement*, std::string> variableKey, size_t sourceReg)
    : VariableKey(variableKey), sourceReg(sourceReg) {}

    void accept(IRVisitor &visitor) override { visitor.visit(*this); };
};

class Binary : public IntermediateInstruction {
public:
    BinaryOperator binaryOp;
    size_t destinationReg;
    size_t leftOperandReg;
    size_t rightOperandReg;

    Binary(BinaryOperator binaryOp, size_t destinationReg, size_t leftOperandReg, size_t rightOperandReg)
    : binaryOp(binaryOp), destinationReg(destinationReg),leftOperandReg(leftOperandReg), rightOperandReg(rightOperandReg) {}

    void accept(IRVisitor &visitor) override { visitor.visit(*this); };
};

class Unary : public IntermediateInstruction {
public:
    UnaryOperator unaryOp;
    size_t destinationReg;
    size_t operandReg;
    Unary(UnaryOperator unaryOp, size_t destinationReg, size_t operandReg)
    : unaryOp(unaryOp), destinationReg(destinationReg), operandReg(operandReg) {}

    void accept(IRVisitor &visitor) override { visitor.visit(*this); };
};

class Label : public IntermediateInstruction {
public:
    size_t label; //uses a different increment from regs

    explicit Label(size_t label)
    : label(label) {}

    void accept(IRVisitor &visitor) override { visitor.visit(*this); };
};

class Jump : public IntermediateInstruction {
public:
    size_t target; //uses label, not reg

    explicit Jump(size_t target)
    : target(target) {}

     void accept(IRVisitor &visitor) override { visitor.visit(*this); };
};

class Branch : public IntermediateInstruction {
public:
    BinaryOperator comparison; //uses BinaryOperator, limit to only comparators
    size_t leftOperandReg;
    size_t rightOperandReg;
    size_t target; //uses a different increment from regs

    Branch (BinaryOperator comparison, size_t leftOperandReg, size_t rightOperandReg, size_t target)
    : comparison(comparison), leftOperandReg(leftOperandReg), rightOperandReg(rightOperandReg), target(target) {}

    void accept(IRVisitor &visitor) override { visitor.visit(*this); };
};

class BranchZero : public IntermediateInstruction {
public:
    size_t sourceReg;
    size_t target; //uses a different increment from regs
    BranchZero (size_t sourceReg, size_t target)
    : sourceReg(sourceReg), target(target) {}

    void accept(IRVisitor &visitor) override { visitor.visit(*this); };
};

class CallIR : public IntermediateInstruction {
public:
    Function* function; //function name found here
    std::vector<size_t> argRegs; //stores
    size_t destinationReg = 0; //optional, virtual regs start at v1, so v0 means doesn't exist
    CallIR(Function* function, std::vector<size_t> argRegs, size_t destinationReg)
    : function(function), argRegs(std::move(argRegs)), destinationReg(destinationReg) {}

    void accept(IRVisitor &visitor) override { visitor.visit(*this); };
};

class Return : public IntermediateInstruction {
public:
    size_t sourceReg = 0; //optional, virtual regs start at v1, so v0 means doesn't exist
    Return(size_t sourceReg)
    : sourceReg(sourceReg) {}
    Return() = default;

    void accept(IRVisitor &visitor) override { visitor.visit(*this); };
};




// Intermediate representations of Program and Function, to keep seperate from the original AST

class IRFunction {
public:
    std::string functionName;
    std::vector<Param> parameters;
    std::vector<std::unique_ptr<IntermediateInstruction>> instructions;

    std::vector<VirtualRegOrderMD> virtualRegOrder; //filled in IRRegisterAllocatorVisitor

    std::unordered_map<size_t, TempRegMapMD> tempRegMap; //filled by IRRegisterAllocatorVisitor::regTempMapping key = Vreg
    std::vector<std::pair<size_t, size_t>> spilledRegs; //filled by IRRegisterAllocatorVisitor::regTempMapping, VReg : spill label number
    std::unordered_map<size_t, std::vector<size_t>> clobberedRegMap; //key : index of call, value: vector of clobbered regs

    Function* astFunction; //filled by IRGenVisitor
    size_t maxReg = 0; //filled during IRGen
    size_t spillCount = 0; //number of spills, filled in IRRegisterAllocatorVisitor


    IRFunction(std::string functionName, std::vector<Param> parameters)
    : functionName(std::move(functionName)), parameters(std::move(parameters)) {} ;
};

class IRProgram {
public:
    std::vector<std::unique_ptr<IRFunction>> IRFunctions;

    IRProgram() = default;


};







#endif //NTR_TOOLCHAIN_IR_H