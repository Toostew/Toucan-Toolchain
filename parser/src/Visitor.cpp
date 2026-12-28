//
// Created by tooka on 31/10/2026.
//

#include "Node.h"
#include "parser.h"
#include "Visitor.h"

#include "exceptions.h"


//DumpVisitor

void DumpVisitor::visit(Literal_BOOL& literal_bool) {
    printIndent();
    std::cout << "BOOL " <<(literal_bool.value ? "TRUE" : "FALSE") << " ";
    printLines(literal_bool.lines);
}

void DumpVisitor::visit(Literal_INT& literal_int) {
    printIndent();
    std::cout << "INT " << literal_int.value << " ";
    printLines(literal_int.lines);
}

void DumpVisitor::visit(Block& block) {
    printIndent();
    std::cout << "BLOCK ";
    printLines(block.lines);

    depth++;
    for (const std::unique_ptr<Statement>& statement : block.statements) {
        statement->accept(*this);
    }
    depth--;
}
void DumpVisitor::visit(Function& function) {
    printIndent();
    std::cout << "FUNCTION " << function.functionName << "(";
    for (int i = 0; i < function.parameters.size(); i++) {
        std::cout << getVarType(function.parameters[i].varType) << " ";
        std::cout << function.parameters[i].name;
        if (i < function.parameters.size() - 1) {
            std::cout << ", ";
        }
    }
    std::cout << ") ";
    std::cout << "(" << getVarType(function.returnType) << ") ";
    printLines(function.lines);
    depth++;
    function.functionBlock.accept(*this);
    depth--;
}
void DumpVisitor::visit(Program& program) {
    printIndent();
    std::cout << "PROGRAM" << "\n";
    depth++;
    for (const std::unique_ptr<Function>& function : program.functions) {
        function->accept(*this);
    }
    depth--;
}

void DumpVisitor::visit(IfStatement& ifStatement) {
    printIndent();
    std::cout << "IF" << " ";
    printLines(ifStatement.lines);
    depth++;
    printIndent();
    std::cout << "COND" << "\n";
    depth++;
    ifStatement.ifCondition->accept(*this);
    depth--;
    printIndent();
    std::cout << "THEN" << "\n";
    depth++;
    ifStatement.ifBlock->accept(*this);
    depth--;
    switch (ifStatement.ifStatementType) {
        case IfStatementType::IF:
            break;
        case IfStatementType::IFELSE:
            printIndent();
            std::cout << "ELSE" << "\n";
            depth++;
            ifStatement.elseBlock->accept(*this);
            depth--;
            break;
        case IfStatementType::IFELSEIF:
            printIndent();
            std::cout << "ELSE" << "\n";
            depth++;
            ifStatement.elseIf->accept(*this);
            depth--;
            break;
    }
    depth--;
}
void DumpVisitor::visit(ForStatement& forStatement) {
    printIndent();
    std::cout << "FOR" << " ";
    printLines(forStatement.lines);
    depth++;
    printIndent();
    std::cout << "INIT" << "\n";
    depth++;
    forStatement.forInit->accept(*this);
    depth--;
    printIndent();
    std::cout << "COND" << "\n";
    depth++;
    forStatement.forCondition->accept(*this);
    depth--;
    printIndent();
    std::cout << "INCR" << "\n";
    depth++;
    forStatement.forIncrement->accept(*this);
    depth--;
    forStatement.block->accept(*this);
    depth--;
}
void DumpVisitor::visit(WhileStatement& whileStatement) {
    printIndent();
    std::cout << "WHILE" << " ";
    printLines(whileStatement.lines);
    depth++;
    printIndent();
    std::cout << "COND" << "\n";
    depth++;
    whileStatement.condition->accept(*this);
    depth--;
    whileStatement.block->accept(*this);
    depth--;
}
void DumpVisitor::visit(ReturnStatement& returnStatement) {
    printIndent();
    std::cout << "RETURN" << " ";
    printLines(returnStatement.lines);
    depth++;
    if (returnStatement.returnExpression) {
        //is populated
        returnStatement.returnExpression->accept(*this);
    } else {
        //not; is a void return

    }
    depth--;
}
void DumpVisitor::visit(ExpressStatement& expressStatement) {
    printIndent();
    std::cout << "EXPRESS STATEMENT" << " ";
    printLines(expressStatement.lines);
    depth++;
    expressStatement.expression->accept(*this);
    depth--;
}
void DumpVisitor::visit(VarDeclarationStatement& varDeclarationStatement) {
    printIndent();
    std::cout << "VAR DECLARATION " << getVarType(varDeclarationStatement.varType) << " " << varDeclarationStatement.varName << " ";
    printLines(varDeclarationStatement.lines);
    depth++;
    varDeclarationStatement.expression->accept(*this);
    depth--;
}

void DumpVisitor::visit(UnaryExpression& unaryExpression) {
    printIndent();
    std::cout << "UNARY " << getUnaryOperator(unaryExpression.op) << " ";
    printLines(unaryExpression.lines);
    depth++;
    unaryExpression.operand->accept(*this);
    depth--;
}
void DumpVisitor::visit(BinaryExpression& binaryExpression) {
    printIndent();
    std::cout << "OP " <<getBinaryOperator(binaryExpression.op) << " ";
    printLines(binaryExpression.lines);
    depth++;
    binaryExpression.leftOperand->accept(*this);
    binaryExpression.rightOperand->accept(*this);
    depth--;
}
void DumpVisitor::visit(AssignExpression& assignExpression) {
    printIndent();
    std::cout << "ASSIGN " << assignExpression.target << " ";
    printLines(assignExpression.lines);
    depth++;
    assignExpression.expression->accept(*this);
    depth--;
}
void DumpVisitor::visit(VariableReference& variableReference) {
    printIndent();
    std::cout << "VAR " << variableReference.varName << " ";
    printLines(variableReference.lines);
}
void DumpVisitor::visit(Call& call) {
    printIndent();
    std::cout << "CALL " << call.functionName << " ";
    printLines(call.lines);
    depth++;
    printIndent();
    std::cout << "ARGS" << "\n";
    depth ++;
    for (const std::unique_ptr<Expression>& arg : call.arguments) {
        arg->accept(*this);
    }
    depth--;
    depth--;
}


void DumpVisitor::printIndent() {

    for (int i = 0; i < depth; i++) {
        std::cout << "  "; //double space
    }
}

void DumpVisitor::printLines(std::pair<size_t,size_t> lines) {
    if (lines.first == lines.second) {
        //single line
        std::cout << "[" << lines.first << "]"<<"\n";
    } else {
        //multiple lines
        std::cout << "[" << lines.first << "," << lines.second << "]"<<"\n";
    }
}



std::string getVarType(const VarType varType) {
    switch (varType) {
        case VarType::BOOL:
            return "BOOL";
        case VarType::INT:
            return "INT";
        case VarType::VOID:
            return "VOID";
        default:
            return "UNKNOWN";
    }
}

std::string getUnaryOperator(const UnaryOperator unaryOp) {
    switch (unaryOp) {
        case UnaryOperator::NEGATIVE:
            return "NEGATIVE";
        case UnaryOperator::NOT:
            return "NOT";
        default:
            return "UNKNOWN";
    }
}

std::string getBinaryOperator(const BinaryOperator binaryOp) {
    switch (binaryOp) {
        case BinaryOperator::PLUS:
            return "PLUS";
        case BinaryOperator::MINUS:
            return "MINUS";
        case BinaryOperator::MULTIPLY:
            return "MULTIPLY";
        case BinaryOperator::DIVIDE:
            return "DIVIDE";
        case BinaryOperator::AND:
            return "AND";
        case BinaryOperator::OR:
            return "OR";
        case BinaryOperator::EQUAL:
            return "EQUAL";
        case BinaryOperator::NOTEQUAL:
            return "NOTEQUAL";
        case BinaryOperator::MORETHAN:
            return "MORETHAN";
        case BinaryOperator::LESSTHAN:
            return "LESSTHAN";
        case BinaryOperator::MORETHANOREQUAL:
            return "MORETHANOREQUAL";
        case BinaryOperator::LESSTHANOREQUAL:
            return "LESSTHANOREQUAL";
        default:
            return "UNKNOWN";
    }
}




//SemanticVisitor


//check Program has atleast one function called main with no params, get all functions into a central table
void SemanticVisitor::functionSignatureCheck(const Program& program) {

    //populate list
    for (const auto& function : program.functions) {
        functionMD tempMD = {function->parameters, function.get(),function->returnType};
        if (functionTable.find(function->functionName) == functionTable.end()) {
            //functionTable doesn't have this entry
            functionTable[function->functionName] = tempMD;
        } else {
            //duplicate function names
            std::string message = "Multiple functions with the same name " + function->functionName + " not allowed";
            errors.push_back(error{message,function->lines});
        }

    }

    //check list for main with no params
    int mainCount = 0;
    VarType returnType = VarType::UNKNOWN;
    for (const auto& function : functionTable) {
        if (function.first == "main") {
            if (function.second.parameters.empty()) {
                //no params no problem
                mainCount++;
                returnType = function.second.returnType;
            } else {
                std::string message = "main function must be parameterless";
                errors.push_back(error{message,std::pair<size_t,size_t>{0,0}});
            }
        }
    }
    if (mainCount == 0) {
        errors.push_back(error{"no parameterless main function", std::pair<size_t,size_t>{0,0}});
    }

    //check returnType
    if (returnType != VarType::INT && mainCount == 1) {
        errors.push_back(error{"returnType of main function must be int", std::pair<size_t,size_t>{0,0}});
    }

}



void SemanticVisitor::functionBodyCheck(Program &program) {
    program.accept(*this);
}


void SemanticVisitor::visit(Program &program) {

    for (const auto& function : program.functions) {
        function->accept(*this);
    }

}


void SemanticVisitor::visit(Function &function) {
    //return type must match!

    //check the number of parameters, should not exceed 8 always
    if (function.parameters.size() > 8) {
        std::string message = "Function '" + function.functionName + "' has more than 8 arguments";
        errors.push_back(error{message,std::pair<size_t,size_t>{function.lines.first,function.lines.first}});
    }

    std::unordered_map<std::string, variableMD> variableTable;
    for (const auto& param : function.parameters) {
        auto var = variableTable.find(param.name);
        if (var != variableTable.end()) {
            //match, shouldnt
            std::string message = "parameter " + param.name + " in " + function.functionName + " is already defined";
            errors.push_back(error{message,std::pair<size_t,size_t>{function.lines.first,function.lines.first}});
        }
        //params ONLY have name and vartype, hence we cannot provide a ptr. so we provide nullptr, this helps seperate params and actual varDeclarationStatements
        variableTable[param.name] = variableMD{param.varType,nullptr,std::pair<size_t,size_t>{function.lines.first,function.lines.first}}; //duplicate params overwrite, doesnt matter
    }
    variableTableStack.push_back(variableTable);
    currFunctionReturnType = function.returnType;

    function.functionBlock.accept(*this);
    if (function.returnType != VarType::VOID && !hasReturn) {
        std::string message = "function " + function.functionName + " does not have sufficient returns of type " + getVarType(function.returnType);
        errors.push_back(error{message,function.lines});
    }

    variableTableStack.pop_back();
    currFunctionReturnType = VarType::UNKNOWN;
}

void SemanticVisitor::visit(Block& block) {
    std::unordered_map<std::string, variableMD> variableTable;
    variableTableStack.push_back(variableTable);

    //detect the first occurrence of a return statement
    //every statement AFTER that is non-reachable (warning)
    bool localHasReturn = false;
    bool hasWarned = false;
    std::pair<size_t,size_t> lines = block.lines;
    for (const auto& statement : block.statements) {
        if (localHasReturn && !hasWarned) {
            hasWarned = true;
            lines.first = statement->lines.first;
        }
        statement->accept(*this);
        if (hasReturn) {
            localHasReturn = true;
        }
    }
    if (localHasReturn && hasWarned) {
        warnings.push_back(error{"Code unreachable",lines});
    }

    variableTableStack.pop_back();
    hasReturn = localHasReturn;
}

void SemanticVisitor::visit(IfStatement &ifStatement) {

    ifStatement.ifCondition->accept(*this);
    //we detect anything that isnt bool and unknown. unknown will already get an error reported anyway
    if (ifStatement.ifCondition->varType != VarType::BOOL && ifStatement.ifCondition->varType != VarType::UNKNOWN) {
        errors.push_back(error{"If condition requires boolean expression",ifStatement.lines});
    }

    bool localIfHasReturn = false;
    bool localElseHasReturn = false;
    if (ifStatement.ifStatementType == IfStatementType::IF) {
        //if then
        ifStatement.ifBlock->accept(*this);
        localIfHasReturn = false;
    }
    else {
        //if else if, if else
        ifStatement.ifBlock->accept(*this);
        localIfHasReturn = hasReturn;
        ifStatement.elseBlock == nullptr ? ifStatement.elseIf->accept(*this) : ifStatement.elseBlock->accept(*this);
        localElseHasReturn = hasReturn;

        localIfHasReturn = localIfHasReturn && localElseHasReturn;
    }
    hasReturn = localIfHasReturn;
}

void SemanticVisitor::visit(WhileStatement &whileStatement) {
    whileStatement.condition->accept(*this);

    if (whileStatement.condition->varType != VarType::BOOL && whileStatement.condition->varType != VarType::UNKNOWN) {
        errors.push_back(error{"while condition requires boolean expression",whileStatement.lines});
    }

    whileStatement.block->accept(*this);
    hasReturn = false;
}

void SemanticVisitor::visit(ForStatement &forStatement) {
    std::unordered_map<std::string, variableMD> variableTable;
    variableTableStack.push_back(variableTable);
    forStatement.forInit->accept(*this);
    forStatement.forCondition->accept(*this);
    if (forStatement.forCondition->varType != VarType::BOOL && forStatement.forCondition->varType != VarType::UNKNOWN) {
        errors.push_back(error{"For condition requires boolean expression",forStatement.lines});
    }
    forStatement.forIncrement->accept(*this);
    forStatement.block->accept(*this);
    variableTableStack.pop_back();
    hasReturn = false;
}

void SemanticVisitor::visit(ReturnStatement &returnStatement) {
    if (returnStatement.returnExpression != nullptr) {
        returnStatement.returnExpression->accept(*this);
        if (returnStatement.returnExpression->varType == VarType::VOID  && returnStatement.returnExpression->varType != VarType::UNKNOWN) {
            errors.push_back(error{"Void returns cannot have expressions",returnStatement.lines});

        }
        else if (returnStatement.returnExpression->varType != currFunctionReturnType && returnStatement.returnExpression->varType != VarType::UNKNOWN) {
            errors.push_back(error{"Invalid return type, expected " + getVarType(currFunctionReturnType) + ", got " + getVarType(returnStatement.returnExpression->varType),returnStatement.lines});
        }

    } else {
        //has no return expression. now must check
        if (currFunctionReturnType != VarType::VOID && currFunctionReturnType != VarType::UNKNOWN) {
            errors.push_back(error{"Invalid return type, expected " + getVarType(currFunctionReturnType) + ", got void",returnStatement.lines});
        }


    }
    hasReturn = true;
}

void SemanticVisitor::visit(ExpressStatement &expressStatement) {
    expressStatement.expression->accept(*this);
    hasReturn = false;
}

void SemanticVisitor::visit(VarDeclarationStatement &varDeclarationStatement) {
    varDeclarationStatement.expression->accept(*this);
    if (varDeclarationStatement.varType != varDeclarationStatement.expression->varType && varDeclarationStatement.expression->varType != VarType::UNKNOWN) {
        //var declaration does not match the type produced by the expression
        std::string message = "var " + varDeclarationStatement.varName + " expected an expression of type " + getVarType(varDeclarationStatement.varType) + ", got " + getVarType(varDeclarationStatement.expression->varType);
        errors.push_back(error{message,varDeclarationStatement.lines});
    }
    std::pair<std::string, variableMD> var = findVariable(varDeclarationStatement.varName);
    if (var.first != "" && var.second.varType != VarType::UNKNOWN) {
        errors.push_back(error{"var " + var.first + " already defined",var.second.lines});
    } else {
        //no duplicates
        //this adds the variable into the topmost map. note that we use a stack so nested scopes have access to variables declared in parent scope but not sibling
        variableTableStack.back()[varDeclarationStatement.varName] = variableMD{varDeclarationStatement.varType,&varDeclarationStatement,varDeclarationStatement.lines};
    }
    hasReturn = false;
}

void SemanticVisitor::visit(UnaryExpression &unaryExpression) {
    unaryExpression.operand->accept(*this);
    if (((unaryExpression.operand->varType == VarType::BOOL && unaryExpression.op == UnaryOperator::NOT))) {
        //BOOL and NOT
        unaryExpression.varType = VarType::BOOL;
    }
    else if ((unaryExpression.operand->varType == VarType::INT && unaryExpression.op == UnaryOperator::NEGATIVE)) {
        //INT and NEG
        unaryExpression.varType = VarType::INT;
    } else {
        //Illegal combination
        //secondary check for UNKNOWN because fuck me I am not writing the stupid fucking long ass expression in one stupid fucking line
        if (unaryExpression.operand->varType != VarType::UNKNOWN) {
            errors.push_back(error{"unary expression type mismatch",unaryExpression.lines});
        }

    }
}

void SemanticVisitor::visit(BinaryExpression &binaryExpression) {
    binaryExpression.leftOperand->accept(*this);
    binaryExpression.rightOperand->accept(*this);
    if ((binaryExpression.op == BinaryOperator::AND || binaryExpression.op == BinaryOperator::OR) ) {
        //logicals, operands must be bools
        if ((binaryExpression.leftOperand->varType == VarType::BOOL && binaryExpression.rightOperand->varType == VarType::BOOL)) {
            binaryExpression.varType = VarType::BOOL;
        } else {
            if (binaryExpression.leftOperand->varType != VarType::UNKNOWN && binaryExpression.rightOperand->varType != VarType::UNKNOWN) {
                errors.push_back(error{"binary expression type mismatch, expected BOOL",binaryExpression.lines});
            }

        }
    }
    else if (binaryExpression.op == BinaryOperator::PLUS || binaryExpression.op == BinaryOperator::MINUS || binaryExpression.op == BinaryOperator::MULTIPLY || binaryExpression.op == BinaryOperator::DIVIDE) {
        //arithmetic, operands must be ints
        if (binaryExpression.leftOperand->varType == VarType::INT && binaryExpression.rightOperand->varType == VarType::INT) {
            binaryExpression.varType = VarType::INT;
        } else {
            if (binaryExpression.leftOperand->varType != VarType::UNKNOWN && binaryExpression.rightOperand->varType != VarType::UNKNOWN) {
                errors.push_back(error{"binary expression type mismatch, expected INT",binaryExpression.lines});
            }
        }
    }
    else if (binaryExpression.op == BinaryOperator::EQUAL || binaryExpression.op == BinaryOperator::NOTEQUAL) {
        //equality, operands must be same type
        if ((binaryExpression.leftOperand->varType == binaryExpression.rightOperand->varType) && binaryExpression.leftOperand->varType != VarType::UNKNOWN && binaryExpression.leftOperand->varType != VarType::VOID) {
            binaryExpression.varType = VarType::BOOL;
        } else {
            if (binaryExpression.leftOperand->varType != VarType::UNKNOWN && binaryExpression.rightOperand->varType != VarType::UNKNOWN && binaryExpression.leftOperand->varType != binaryExpression.rightOperand->varType) {
                //reject unknowns and check if they are type mismatched
                errors.push_back(error{"binary expression type mismatch, expected same type for both operands",binaryExpression.lines});
            }
            if (binaryExpression.leftOperand->varType == VarType::VOID || binaryExpression.rightOperand->varType == VarType::VOID) {
                //check if void type
                errors.push_back(error{"void cannot be used for binary expressions",binaryExpression.lines});
            }
        }

    } else {
        //comparators, operands must be ints
        if (binaryExpression.leftOperand->varType == VarType::INT && binaryExpression.rightOperand->varType == VarType::INT) {
            binaryExpression.varType = VarType::BOOL; //produces bool
        } else {
            if (binaryExpression.leftOperand->varType != VarType::UNKNOWN && binaryExpression.rightOperand->varType != VarType::UNKNOWN) {
                errors.push_back(error{"binary expression type mismatch, expected int",binaryExpression.lines});
            }
        }
    }

}

//this peice of shit code has drained so much of my life ill never get back
void SemanticVisitor::visit(AssignExpression &assignExpression) {
    std::pair<std::string, variableMD> var = findVariable(assignExpression.target);
    if (var.first == "" && var.second.varType == VarType::UNKNOWN) {
        //no duplicates
        errors.push_back(error{"var " + assignExpression.target + " is not defined",assignExpression.lines});
    }
    assignExpression.expression->accept(*this);
    if ((assignExpression.expression->varType != var.second.varType && var.first != "") && assignExpression.expression->varType != VarType::UNKNOWN) {
        errors.push_back(error{"var " + assignExpression.target + " expected an expression of type " + getVarType(var.second.varType) + ", got " + getVarType(assignExpression.expression->varType),assignExpression.lines});
    } else {
        assignExpression.varType = var.second.varType;
        assignExpression.declaration = var.second.varDeclarationStatementOrName;


    }
}


void SemanticVisitor::visit(Call &call) {
   auto iter = functionTable.find(call.functionName);
    if (iter != functionTable.end()) {
        //found, check args
        if (iter->second.parameters.size() != call.arguments.size()) {
            errors.push_back(error{"function " + call.functionName + " parameters count mismatch", call.lines});
        }
        else {

            for (int i = 0; i < call.arguments.size(); i++) {
            call.arguments[i]->accept(*this);
                if (call.arguments[i]->varType != iter->second.parameters[i].varType && call.arguments[i]->varType != VarType::UNKNOWN) {
                    errors.push_back(error{iter->first + " expected parameter of type " + getVarType(iter->second.parameters[i].varType) + ", got " + getVarType(call.arguments[i]->varType),call.arguments[i]->lines});
                }
            }
            call.varType = iter->second.returnType;
            call.function = iter->second.function;
        }

    } else {
        //could not find
        errors.push_back(error{"Call for function " + call.functionName + " not found",call.lines});
    }
}

void SemanticVisitor::visit(VariableReference &variableReference) {
    const std::pair<std::string, variableMD> var = findVariable(variableReference.varName);
    if (var.first == "" && var.second.varType == VarType::UNKNOWN) {
        errors.push_back(error{"variable " + variableReference.varName + " is not defined",variableReference.lines});
    } else {
        variableReference.varType = var.second.varType;
        variableReference.declaration = var.second.varDeclarationStatementOrName;

    }
}

void SemanticVisitor::visit(Literal_BOOL &literalBool) {}

void SemanticVisitor::visit(Literal_INT &literalInt) {}

void SemanticVisitor::printErrors() {
    int i = 0;
    for (auto &error : errors) {
        std::cout << "ERROR" <<"[" + std::to_string(error.lines.first) + "]";
        std::cout << "[" + std::to_string(error.lines.second) + "]: ";
        std::cout << error.message << std::endl;
    }
}

void SemanticVisitor::printWarnings() {
    int i = 0;
    for (auto &warning : warnings) {
        std::cout << "WARNING" <<"[" + std::to_string(warning.lines.first) + "]";
        std::cout << "[" + std::to_string(warning.lines.second) + "]: ";
        std::cout << warning.message << std::endl;
    }
}

//we check the entire stack, hence nested scopes have access to variables in parent scopes
std::pair<std::string, variableMD> SemanticVisitor::findVariable(const std::string& varName) {

    for (const auto& variableTable : variableTableStack) {
        auto var = variableTable.find(varName);
        if (var != variableTable.end()) {
            return std::pair<std::string, variableMD>({var->first,var->second});
        }
    }
    //could not find a copy
    return std::pair<std::string, variableMD>({"",variableMD{VarType::UNKNOWN, nullptr,std::pair<size_t,size_t>(0,0)}});
}






//entrypoint into program
void VariableVisitor::layoutStackFrame(Program &program) {
    program.accept(*this);
}

//print the stack frame for a given function
void VariableVisitor::printStackFrame(const Function &function) {
    std::cout << "function: " << function.functionName << std::endl;
    std::cout << "  " << "Min Stack Frame size: " << function.function_frame.currOffset<<std::endl;
    std::cout << "  " << "Stack Frame: " << std::endl;
    std::cout << "  " << "  " << "Var" << "   |   "<< "Offset"<<std::endl;
    std::cout << "  " << "  "  << "s0" <<  "       "<< "0" << std::endl;
    if (function.hasCall) {
        //non-leaf
        std::cout << "  " << "  " << "ra" <<  "       "<< DATA_BYTES << std::endl;

    }
    for (const std::pair<std::variant<VarDeclarationStatement*, std::string>, size_t>& var : function.function_frame.variableOffset) {
         if (std::holds_alternative<VarDeclarationStatement*>(var.first)) {
             std::cout << "  " << "  "  << std::get<VarDeclarationStatement*>(var.first)->varName << "       " << var.second << std::endl;
         } else {
             //holds string
             std::cout << "  " << "  "  << std::get<std::string>(var.first) << "       " << var.second << std::endl;
         }
    }
}




//we need to check for local vars, which appear as VarDeclarationStatement
//we also need to detect function calls, which appear as Call
//VarDeclarationStatement is a statement and can appear in Blocks, hence can be found nested inside if, for, while loops
//Calls can be found inside any expression. we need only find them once to render this function a non-leaf, otherwise it is a leaf
void VariableVisitor::visit(Program& program) {
    size_t tempFrameSize = 0;
    for (std::unique_ptr<Function>& function : program.functions) {
        this->hasCall = false; //reset flag
        this->variableOffset.clear(); // clear variable Offsets for this function



        function->accept(*this);
        function->hasCall = this->hasCall;
        if (this->hasCall) {
            //non-leaf function; must store ra and caller fp
            //all previously computed offsets need to be shifted down 8 bytes to make way for ra and caller fp
            for (auto& var : this->variableOffset) {
                var.second += 8; //NOTE: offsets are strictly DOWN from the s0, since stack frame grows downwards towards lower addresses
            }
            tempFrameSize = 8 + this->variableOffset.size()*DATA_BYTES;

        } else {
            //leaf function; doesnt need to store return address, but it does store caller fp at s0, so reserve 4 bytes
            //all previously computed offsets need to be shifted down 4 bytes to make way for fp, the word stored at s0
            for (auto& var : this->variableOffset) {
                var.second += 4;
            }
            tempFrameSize = 4 + this->variableOffset.size()*DATA_BYTES;
        }



        //round up to nearest multiple of 16 (deprecated)
        //tempFrameSize = ((tempFrameSize + 15)/16)*16;


        function->function_frame.currOffset = tempFrameSize; //this is the offset/size currently
        function->function_frame.variableOffset = std::move(this->variableOffset); //move ownership

    }
}

void VariableVisitor::visit(Function &function) {
    //The compiler supports up to 8 arguments
    //in  a full frame stack, arguments come after ra and s0, but before local vars


    //we dont add to the function's vector yet, we are collecting these in the class vector. The values will be handed over later
    for (const Param& param : function.parameters) {
        this->variableOffset.push_back(std::pair<std::string, size_t>({param.name,this->variableOffset.size()*DATA_BYTES}));
    }
    function.functionBlock.accept(*this); //evaluate block
}

void VariableVisitor::visit(Block &block) {

    //we need to check everything in case a Call was made
    //TODO: ideally, we only ever need to spot a call once, so we dont have to scan any further. We also only need to check for VarDeclarationStatement
    for (const auto& statement : block.statements) {
        statement->accept(*this);
    }

}

void VariableVisitor::visit(VarDeclarationStatement &varDeclarationStatement) {
    //check for call, if it not already found
    if (!this->hasCall) {
        varDeclarationStatement.expression->accept(*this);
    }


    //var declaration, add this to the vector
    this->variableOffset.push_back(std::pair<VarDeclarationStatement*, size_t>({&varDeclarationStatement,this->variableOffset.size()*DATA_BYTES}));
}

void VariableVisitor::visit(IfStatement &ifStatement) {
    //check for call, if not already found
    if (!this->hasCall) {
        ifStatement.ifCondition->accept(*this);
    }


    //depends on what type of ifstatement this is
    ifStatement.ifBlock->accept(*this);
    if (ifStatement.ifStatementType == IfStatementType::IFELSE) {
        ifStatement.elseBlock->accept(*this);

    } else if (ifStatement.ifStatementType == IfStatementType::IFELSEIF) {
        ifStatement.elseIf->accept(*this);
    }
}

void VariableVisitor::visit(WhileStatement &whileStatement) {
    if (!this->hasCall) {
        whileStatement.condition->accept(*this);
    }

    whileStatement.block->accept(*this);
}

void VariableVisitor::visit(ForStatement &forStatement) {
    if (!this->hasCall) {
        forStatement.forCondition->accept(*this);
        forStatement.forIncrement->accept(*this);
    }

    forStatement.forInit->accept(*this); //is a varDeclaration
    forStatement.block->accept(*this); //blocks may have varDeclareStatements
}

void VariableVisitor::visit(ReturnStatement &returnStatement) {
    if (!this->hasCall && returnStatement.returnExpression != nullptr ) {
        //void returns have nullptr so attempting to accept would cause a segfault, we catch that here
        returnStatement.returnExpression->accept(*this);
    }
}

void VariableVisitor::visit(Call &call) {
    this->hasCall = true; //set to true
}

void VariableVisitor::visit(ExpressStatement &expressStatement) {
    if (!this->hasCall) {
        expressStatement.expression->accept(*this);
    }
}

void VariableVisitor::visit(AssignExpression &assignExpression) {
    if (!this->hasCall) {
        assignExpression.expression->accept(*this);
    }
}

void VariableVisitor::visit(BinaryExpression &binaryExpression) {
    if (!this->hasCall) {
        binaryExpression.leftOperand->accept(*this);
        binaryExpression.rightOperand->accept(*this);
    }
}

void VariableVisitor::visit(UnaryExpression &unaryExpression) {
    if (!this->hasCall) {
        unaryExpression.operand->accept(*this);
    }
}

void VariableVisitor::visit(VariableReference &variableReference) {
    //do nothing
}

void VariableVisitor::visit(Literal_BOOL &literalBool) {
    //do nothing
}

void VariableVisitor::visit(Literal_INT &literalInt) {
    //do nothing
}


//IRGenVisitor

void IRGenVisitor::genIR(Program &program) {
    program.accept(*this);
}



void IRGenVisitor::visit(Program &program) {
    for (const auto& function : program.functions) {
        currVirtualReg = 0; //reset VirtualReg

        function->accept(*this);

    }
}

void IRGenVisitor::visit(Function &function) {
    std::unique_ptr<IRFunction> tempIRFunction = std::make_unique<IRFunction>(function.functionName, function.parameters);
    currFunction = tempIRFunction.get();

    //push back and move into IRProgram's vector of IRFunctions
    currIRProgram.IRFunctions.push_back(std::move(tempIRFunction));


    function.functionBlock.accept(*this);
}


void IRGenVisitor::visit(Block &block) {
    for (const auto& statement : block.statements) {

        statement->accept(*this);
    }
}

void IRGenVisitor::visit(IfStatement &ifStatement) {
    size_t elseLabel = ++currLabel;
    size_t endLabel = ++currLabel;

    //cond
    ifStatement.ifCondition->accept(*this);
    std::unique_ptr<IntermediateInstruction> ifInstruction;
    if (ifStatement.ifStatementType == IfStatementType::IF) {
        ifInstruction = std::make_unique<BranchZero>(resultReg, endLabel);
    }
    else {
        // IFELSE, IFELSEIF
        ifInstruction = std::make_unique<BranchZero>(resultReg, elseLabel);
    }

    //body
    currFunction->instructions.push_back(std::move(ifInstruction));
    ifStatement.ifBlock->accept(*this);
    std::unique_ptr<IntermediateInstruction> jumpInstruction = std::make_unique<Jump>(endLabel);
    currFunction->instructions.push_back(std::move(jumpInstruction));

    //else label
    std::unique_ptr<IntermediateInstruction> elseInstruction = std::make_unique<Label>(elseLabel);
    currFunction->instructions.push_back(std::move(elseInstruction));

    //else body
    if (ifStatement.ifStatementType == IfStatementType::IFELSE) {
        ifStatement.elseBlock->accept(*this);
    }

    //else if
    if (ifStatement.ifStatementType == IfStatementType::IFELSEIF) {
        ifStatement.elseIf->accept(*this);
    }

    //end
    std::unique_ptr<IntermediateInstruction> endInstruction = std::make_unique<Label>(endLabel);
    currFunction->instructions.push_back(std::move(endInstruction));

}

void IRGenVisitor::visit(ForStatement &forStatement) {
    size_t condLabel = ++currLabel;
    size_t breakLabel = ++currLabel;

    //init, cond
    forStatement.forInit->accept(*this);
    std::unique_ptr<IntermediateInstruction> condInstruction = std::make_unique<Label>(condLabel);
    currFunction->instructions.push_back(std::move(condInstruction));
    forStatement.forCondition->accept(*this);
    std::unique_ptr<IntermediateInstruction> branchInstruction = std::make_unique<BranchZero>(resultReg, breakLabel);
    currFunction->instructions.push_back(std::move(branchInstruction));

    //body, increment
    forStatement.block->accept(*this);
    forStatement.forIncrement->accept(*this);
    std::unique_ptr<IntermediateInstruction> jumpInstruction = std::make_unique<Jump>(condLabel);
    currFunction->instructions.push_back(std::move(jumpInstruction));

    //end label
    std::unique_ptr<IntermediateInstruction> breakInstruction = std::make_unique<Label>(breakLabel);
    currFunction->instructions.push_back(std::move(breakInstruction));

}

void IRGenVisitor::visit(WhileStatement &whileStatement) {
    size_t condLabel = ++currLabel;
    size_t breakLabel= ++currLabel;

    //cond
    std::unique_ptr<IntermediateInstruction> condInstruction = std::make_unique<Label>(condLabel);
    currFunction->instructions.push_back(std::move(condInstruction));
    whileStatement.condition->accept(*this); //make condition instructions
    std::unique_ptr<IntermediateInstruction> branchInstruction = std::make_unique<BranchZero>(resultReg, breakLabel);
    currFunction->instructions.push_back(std::move(branchInstruction));

    //body
    whileStatement.block->accept(*this); //create the instructions in body
    std::unique_ptr<IntermediateInstruction> jumpInstruction = std::make_unique<Jump>(condLabel);
    currFunction->instructions.push_back(std::move(jumpInstruction));

    //end label
    std::unique_ptr<IntermediateInstruction> breakInstruction = std::make_unique<Label>(breakLabel);
    currFunction->instructions.push_back(std::move(breakInstruction));

}

void IRGenVisitor::visit(ReturnStatement &returnStatement) {
    std::unique_ptr<IntermediateInstruction> instruction;
    if (returnStatement.returnExpression != nullptr) {
        returnStatement.returnExpression->accept(*this);
        instruction = std::make_unique<Return>(resultReg);
    } else {
        //is nullptr, no expression; hence is void return
        instruction = std::make_unique<Return>(); //use default constructor
    }
    currFunction->instructions.push_back(std::move(instruction));
}

void IRGenVisitor::visit(ExpressStatement &expressStatement) {
    expressStatement.expression->accept(*this);
}

void IRGenVisitor::visit(VarDeclarationStatement &varDeclarationStatement) {
    varDeclarationStatement.expression->accept(*this);
    std::unique_ptr<IntermediateInstruction> instruction = std::make_unique<Store>(&varDeclarationStatement, resultReg);
    currFunction->instructions.push_back(std::move(instruction));
}

void IRGenVisitor::visit(UnaryExpression &unaryExpression) {
    unaryExpression.operand->accept(*this);
    std::unique_ptr<IntermediateInstruction> instruction = std::make_unique<Unary>(unaryExpression.op, ++currVirtualReg, resultReg);
    resultReg = currVirtualReg;
    currFunction->instructions.push_back(std::move(instruction));
}

void IRGenVisitor::visit(BinaryExpression &binaryExpression) {
    std::unique_ptr<IntermediateInstruction> instruction;
    if (binaryExpression.op == BinaryOperator::AND) {
        size_t result = ++currVirtualReg;
        size_t falseLabel = ++currLabel;
        size_t endLabel = ++currLabel;

        //logic check, true, jump
        binaryExpression.leftOperand->accept(*this);
        std::unique_ptr<IntermediateInstruction> leftBranchInstruction = std::make_unique<BranchZero>(resultReg, falseLabel);
        currFunction->instructions.push_back(std::move(leftBranchInstruction));
        binaryExpression.rightOperand->accept(*this);
        std::unique_ptr<IntermediateInstruction> rightBranchInstruction = std::make_unique<BranchZero>(resultReg, falseLabel);
        currFunction->instructions.push_back(std::move(rightBranchInstruction));
        std::unique_ptr<IntermediateInstruction> trueInstruction = std::make_unique<Const>(result, 1); //true
        currFunction->instructions.push_back(std::move(trueInstruction));
        std::unique_ptr<IntermediateInstruction> trueEndJump = std::make_unique<Jump>(endLabel);
        currFunction->instructions.push_back(std::move(trueEndJump));

        //false
        std::unique_ptr<IntermediateInstruction> falseLabelInstruction = std::make_unique<Label>(falseLabel);
        currFunction->instructions.push_back(std::move(falseLabelInstruction));
        std::unique_ptr<IntermediateInstruction> falseInstruction = std::make_unique<Const>(result, 0); //false
        currFunction->instructions.push_back(std::move(falseInstruction));

        //end
        std::unique_ptr<IntermediateInstruction> endLabelInstruction = std::make_unique<Label>(endLabel);
        currFunction->instructions.push_back(std::move(endLabelInstruction));

        resultReg = result;

    }
    else if (binaryExpression.op == BinaryOperator::OR) {
        size_t result = ++currVirtualReg;
        size_t falseLabel = ++currLabel;
        size_t trueLabel = ++currLabel;
        size_t checkRightLabel = ++currLabel;
        size_t endLabel = ++currLabel;

        //logic check, false, jump
        binaryExpression.leftOperand->accept(*this);
        std::unique_ptr<IntermediateInstruction> leftBranchInstruction = std::make_unique<BranchZero>(resultReg, checkRightLabel);
        currFunction->instructions.push_back(std::move(leftBranchInstruction));
        //past this point, must be true
        std::unique_ptr<IntermediateInstruction> trueJumpLeftInstruction = std::make_unique<Jump>(trueLabel);
        currFunction->instructions.push_back(std::move(trueJumpLeftInstruction));


        std::unique_ptr<IntermediateInstruction> checkRightLabelInstruction = std::make_unique<Label>(checkRightLabel);
        currFunction->instructions.push_back(std::move(checkRightLabelInstruction));
        binaryExpression.rightOperand->accept(*this);
        std::unique_ptr<IntermediateInstruction> rightBranchInstruction = std::make_unique<BranchZero>(resultReg, falseLabel); //both false, must be false
        currFunction->instructions.push_back(std::move(rightBranchInstruction));
        //past this point, must be true
        std::unique_ptr<IntermediateInstruction> trueJumpRightInstruction = std::make_unique<Jump>(trueLabel);
        currFunction->instructions.push_back(std::move(trueJumpRightInstruction));

        //true
        std::unique_ptr<IntermediateInstruction> trueLabelInstruction = std::make_unique<Label>(trueLabel);
        currFunction->instructions.push_back(std::move(trueLabelInstruction));
        std::unique_ptr<IntermediateInstruction> trueConstInstruction = std::make_unique<Const>(result, 1);
        currFunction->instructions.push_back(std::move(trueConstInstruction));
        std::unique_ptr<IntermediateInstruction> trueJumpEndInstruction = std::make_unique<Jump>(endLabel);
        currFunction->instructions.push_back(std::move(trueJumpEndInstruction));

        //false
        std::unique_ptr<IntermediateInstruction> falseLabelInstruction = std::make_unique<Label>(falseLabel);
        currFunction->instructions.push_back(std::move(falseLabelInstruction));
        std::unique_ptr<IntermediateInstruction> falseConstInstruction = std::make_unique<Const>(result, 0);
        currFunction->instructions.push_back(std::move(falseConstInstruction));
        std::unique_ptr<IntermediateInstruction> falseJumpEndInstruction = std::make_unique<Jump>(endLabel);
        currFunction->instructions.push_back(std::move(falseJumpEndInstruction));

        //end
        std::unique_ptr<IntermediateInstruction> endLabelInstruction = std::make_unique<Label>(endLabel);
        currFunction->instructions.push_back(std::move(endLabelInstruction));


        resultReg = result;
    }
    else {
        binaryExpression.leftOperand->accept(*this);
        size_t left = resultReg;
        binaryExpression.rightOperand->accept(*this);
        size_t right = resultReg;
        instruction = std::make_unique<Binary>(binaryExpression.op, ++currVirtualReg, left, right);
        currFunction->instructions.push_back(std::move(instruction));
        resultReg = currVirtualReg;
    }
}

void IRGenVisitor::visit(AssignExpression &assignExpression) {
    assignExpression.expression->accept(*this);
    std::unique_ptr<IntermediateInstruction> instruction;
    if (assignExpression.declaration != nullptr) {
        instruction = std::make_unique<Store>(assignExpression.declaration, resultReg);
    } else {
        //is nullptr, is a param; hence use name
        instruction = std::make_unique<Store>(assignExpression.target, resultReg);
    }
    currFunction->instructions.push_back(std::move(instruction));

}

void IRGenVisitor::visit(Literal_BOOL &literalBool) {
    // const [dest] [value]
    std::unique_ptr<IntermediateInstruction> instruction = std::make_unique<Const>(++currVirtualReg, literalBool.value ? 1 : 0);
    currFunction->instructions.push_back(std::move(instruction));
    resultReg = currVirtualReg;

}

void IRGenVisitor::visit(Literal_INT &literalInt) {
    std::unique_ptr<IntermediateInstruction> instruction = std::make_unique<Const>(++currVirtualReg, literalInt.value);
    currFunction->instructions.push_back(std::move(instruction));
    resultReg = currVirtualReg;
}

void IRGenVisitor::visit(VariableReference &variableReference) {
    std::unique_ptr<IntermediateInstruction> instruction;
    if (variableReference.declaration != nullptr) {
        instruction = std::make_unique<Load>( ++currVirtualReg, variableReference.declaration);
    } else {
        // is nullptr, not populated
        instruction = std::make_unique<Load>(++currVirtualReg, variableReference.varName);
    }
    currFunction->instructions.push_back(std::move(instruction));
    resultReg = currVirtualReg;
}

void IRGenVisitor::visit(Call &call) {
    std::vector<size_t> argRegs;
    for (const auto& arg : call.arguments) {
        arg->accept(*this);
        argRegs.push_back(resultReg);
    }
    size_t destReg = (call.varType == VarType::VOID) ? 0 : ++currVirtualReg; //at this point, UNKNOWN vartype is caught earlier so its safe

    std::unique_ptr<IntermediateInstruction> instruction = std::make_unique<CallIR>(call.function, std::move(argRegs), destReg);
    currFunction->instructions.push_back(std::move(instruction));
    resultReg = destReg;

}






















