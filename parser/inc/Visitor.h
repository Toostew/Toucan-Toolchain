//
// Created by tooka on 31/10/2026.
//

#ifndef NTR_TOOLCHAIN_VISITOR_H
#define NTR_TOOLCHAIN_VISITOR_H

#include "Node.h"


typedef struct {
    std::vector<Param> parameters;
    VarType returnType;

}  functionMD; //functionMetaData

typedef struct {
    VarType varType;
    VarDeclarationStatement* varDeclarationStatementOrName; //this is for identification later, since in the same function, there could be similar named vars in sister scopes
    std::pair<size_t,size_t> lines;
} variableMD; //variableMetaData

typedef struct {
    std::string message;
    std::pair<size_t, size_t> lines;

} error;

typedef struct {
    size_t currOffset; //positive value, but in reality ALWAYS refers to addresses lower down from ref point
    std::vector<std::pair<std::variant<VarDeclarationStatement*, std::string>, size_t>> variableOffset; //all values are 4 bytes long.
    std::vector<std::pair<std::string, size_t>> spillOffsets; //these are live values that must be evicted from regs because there arent enough regs to hold all of them
    std::vector<std::pair<std::string, size_t>> calleeOffsets; //any use of callee saved regs must be catalogued here, so they can be saved and restored at prologue/epilogue
} functionFrame;

std::string getVarType(const VarType varType);
std::string getUnaryOperator(const UnaryOperator unaryOp);
std::string getBinaryOperator(const BinaryOperator binaryOp);


class Visitor {
public:
    virtual void visit(Block& block) = 0;
    virtual void visit(Function& function) = 0;
    virtual void visit(Program& program) = 0;
    //statement
    virtual void visit(IfStatement& ifStatement) = 0;
    virtual void visit(ForStatement& forStatement) = 0;
    virtual void visit(WhileStatement& whileStatement) = 0;
    virtual void visit(ReturnStatement& returnStatement) = 0;
    virtual void visit(ExpressStatement& expressStatement) = 0;
    virtual void visit(VarDeclarationStatement& varDeclarationStatement) = 0;
    //expression
    virtual void visit(UnaryExpression& unaryExpression) = 0;
    virtual void visit(BinaryExpression& binaryExpression) = 0;
    virtual void visit(AssignExpression& assignExpression) = 0;
    virtual void visit(Literal_BOOL& literalBool) = 0;
    virtual void visit(Literal_INT& literalInt) = 0;
    virtual void visit(VariableReference& variableReference) = 0;
    virtual void visit(Call& call) = 0;


    virtual ~Visitor() = default;
};

//print into console
class DumpVisitor : public Visitor {
public:
    uint32_t depth = 0;
    void printIndent();
    void printLines(std::pair<size_t,size_t> lines);



    void visit(Block& block) override;
    void visit(Function& function) override;
    void visit(Program& program) override;
    //statement
    void visit(IfStatement& ifStatement) override;
    void visit(ForStatement& forStatement) override;
    void visit(WhileStatement& whileStatement) override;
    void visit(ReturnStatement& returnStatement) override;
    void visit(ExpressStatement& expressStatement) override;
    void visit(VarDeclarationStatement& varDeclarationStatement) override;
    //expression
    void visit(UnaryExpression& unaryExpression) override;
    void visit(BinaryExpression& binaryExpression) override;
    void visit(AssignExpression& assignExpression) override;
    void visit(Literal_BOOL& literalBool) override;
    void visit(Literal_INT& literalInt) override;
    void visit(VariableReference& variableReference) override;
    void visit(Call& call) override;

    virtual ~DumpVisitor() = default;
};


//check if the AST follows rules
class SemanticVisitor : public Visitor {
public:
    std::unordered_map<std::string, functionMD> functionTable;
    std::vector<error> errors;
    std::vector<error> warnings;
    std::vector<std::unordered_map<std::string, variableMD>> variableTableStack; //note that we use a stack so nested scopes have access to variables declared in parent scope but not sibling
    VarType currFunctionReturnType = VarType::UNKNOWN;
    bool hasReturn = false;


    std::pair<std::string, variableMD> findVariable(const std::string& varName);

    void functionSignatureCheck(const Program& program);
    void functionBodyCheck( Program& program);

    void printErrors();
    void printWarnings();

    void visit(Block& block) override;
    void visit(Function& function) override;
    void visit(Program& program) override;
    //statement
    void visit(IfStatement& ifStatement) override;
    void visit(ForStatement& forStatement) override;
    void visit(WhileStatement& whileStatement) override;
    void visit(ReturnStatement& returnStatement) override;
    void visit(ExpressStatement& expressStatement) override;
    void visit(VarDeclarationStatement& varDeclarationStatement) override;
    //expression
    void visit(UnaryExpression& unaryExpression) override;
    void visit(BinaryExpression& binaryExpression) override;
    void visit(AssignExpression& assignExpression) override;
    void visit(Literal_BOOL& literalBool) override;
    void visit(Literal_INT& literalInt) override;
    void visit(VariableReference& variableReference) override;
    void visit(Call& call) override;

    virtual ~SemanticVisitor() = default;



};


//variable visitor populates each function's functionFrame, as os the first step in completing it.
//it will only fill for variableOffset, which covers just s0, ra, args and locals, as well as moving the shared offset
//spills and callee saved are handled elsewhere
class VariableVisitor : public Visitor {
public:

    bool hasCall = false;
    std::vector<std::pair<std::variant<VarDeclarationStatement*, std::string>, size_t>> variableOffset; //all values are 4 bytes long.



    void layoutStackFrame(Program& program); //this lays out the stackframe and detects calls for leaf/non-leaf function classification
    void printStackFrame(const Function& function);



    void visit(Block& block) override;
    void visit(Function& function) override;
    void visit(Program& program) override;
    //statement
    void visit(IfStatement& ifStatement) override;
    void visit(ForStatement& forStatement) override;
    void visit(WhileStatement& whileStatement) override;
    void visit(ReturnStatement& returnStatement) override;
    void visit(ExpressStatement& expressStatement) override;
    void visit(VarDeclarationStatement& varDeclarationStatement) override;
    //expression
    void visit(UnaryExpression& unaryExpression) override;
    void visit(BinaryExpression& binaryExpression) override;
    void visit(AssignExpression& assignExpression) override;
    void visit(Literal_BOOL& literalBool) override;
    void visit(Literal_INT& literalInt) override;
    void visit(VariableReference& variableReference) override;
    void visit(Call& call) override;

    virtual ~VariableVisitor() = default;



};

//IRGenVisitor for generating Intermediate Representation (duh)

class IRGenVisitor : public Visitor {
public:

    void visit(Block& block) override;
    void visit(Function& function) override;
    void visit(Program& program) override;
    //statement
    void visit(IfStatement& ifStatement) override;
    void visit(ForStatement& forStatement) override;
    void visit(WhileStatement& whileStatement) override;
    void visit(ReturnStatement& returnStatement) override;
    void visit(ExpressStatement& expressStatement) override;
    void visit(VarDeclarationStatement& varDeclarationStatement) override;
    //expression
    void visit(UnaryExpression& unaryExpression) override;
    void visit(BinaryExpression& binaryExpression) override;
    void visit(AssignExpression& assignExpression) override;
    void visit(Literal_BOOL& literalBool) override;
    void visit(Literal_INT& literalInt) override;
    void visit(VariableReference& variableReference) override;
    void visit(Call& call) override;

    virtual ~IRGenVisitor() = default;

};







#endif //NTR_TOOLCHAIN_VISITOR_H