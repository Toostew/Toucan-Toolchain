//
// Created by tooka on 27/12/2026.
//

#include "IntermediateRepresentation.h"
#include "Visitor.h"

void IRPrintVisitor::printIR(IRProgram &irprogram) {
    for (const auto& IRFunction : irprogram.IRFunctions) {
        std::cout << "Function: " << IRFunction->functionName << std::endl;
        indent++;
        for (const auto& instruction : IRFunction->instructions) {
            instruction->accept(*this);
        }
        indent--;
    }
}

void IRPrintVisitor::printIndent() {
    for (int i = 0; i < indent; i++) {
        std::cout << "  ";
    }
}

void IRPrintVisitor::printLR(bool label, size_t no) {
    if (label) {
        std::cout << "L" << no;
    } else {
        std::cout << "V" << no;
    }
}



void IRPrintVisitor::visit(Const &c) {
    printIndent();
    printLR(false, c.destinationReg);
    std::cout << " = const " << c.value << std::endl;
}

void IRPrintVisitor::visit(Load &load) {
    printIndent();
    printLR(false, load.destinationReg);
    std::cout << " = Load ";
    if (std::holds_alternative<VarDeclarationStatement*>(load.VariableKey)) {
        std::cout << std::get<VarDeclarationStatement*>(load.VariableKey)->varName;
    } else {
        //string
        std::cout << std::get<std::string>(load.VariableKey);
    }
    std::cout << std::endl;
}

void IRPrintVisitor::visit(Store &store) {
    printIndent();
    std::cout << "Store ";
    if (std::holds_alternative<VarDeclarationStatement*>(store.VariableKey)) {
        std::cout << std::get<VarDeclarationStatement*>(store.VariableKey)->varName;
    } else {
        //string
        std::cout << std::get<std::string>(store.VariableKey);
    }
    std::cout << " ";
    printLR(false, store.sourceReg);
    std::cout << std::endl;

}

void IRPrintVisitor::visit(Binary &binary) {
    printIndent();
    printLR(false, binary.destinationReg);
    std::cout << " = ";
    printLR(false, binary.leftOperandReg);
    std::cout << " " << getBinaryOperator(binary.binaryOp) << " ";
    printLR(false, binary.rightOperandReg);
    std::cout << std::endl;
}

void IRPrintVisitor::visit(Unary &unary) {
    printIndent();
    IRPrintVisitor::printLR(false, unary.destinationReg);
    std::cout << " = " <<getUnaryOperator(unary.unaryOp);
    IRPrintVisitor::printLR(false, unary.operandReg);
    std::cout << std::endl;
}

void IRPrintVisitor::visit(Label &label) {
    printLR(true, label.label);
    std::cout << ": " << std::endl;
    //indent here supposedly
}

void IRPrintVisitor::visit(Jump &jump) {
    printIndent();
    std::cout << "Jump ";
    printLR(true, jump.target);
    std::cout << std::endl;
}

void IRPrintVisitor::visit(Branch &branch) {
    printIndent();
    std::cout << "Branch ";
    IRPrintVisitor::printLR(false, branch.leftOperandReg);
    std::cout << " " << getBinaryOperator(branch.comparison) << " ";
    IRPrintVisitor::printLR(false, branch.rightOperandReg);
    std::cout << " ";
    IRPrintVisitor::printLR(true, branch.target);
    std::cout << std::endl;
}

void IRPrintVisitor::visit(BranchZero &branchZero) {
    printIndent();
    std::cout << "BranchZero ";
    printLR(false, branchZero.sourceReg);
    std::cout << " ";
    printLR(true, branchZero.target);
    std::cout << std::endl;
}

void IRPrintVisitor::visit(CallIR &callIR) {
    printIndent();
    if (callIR.destinationReg != 0) {
        // non-void

        printLR(false, callIR.destinationReg);
        std::cout << " = ";
    }
    std::cout << "Call " << callIR.function->functionName << "(";
    if (callIR.argRegs.size() > 0) {
        //1 or more
        for (int i =0; i < callIR.argRegs.size(); i++) {
            if (i == callIR.argRegs.size() - 1) {
                //very last arg doesn't need a comma
                printLR(false, callIR.argRegs[i]);
            } else {
                //with comma
                printLR(false, callIR.argRegs[i]);
                std::cout << ", ";
            }

        }
    }
    std::cout << ")";
    std::cout << std::endl;

}

void IRPrintVisitor::visit(Return &r) {
    printIndent();
    if (r.sourceReg == 0) {
        // void return
        std::cout << "Return" << std::endl;
    } else {
        // variable return
        std::cout << "Return ";
        printLR(false, r.sourceReg);
        std::cout << std::endl;
    }
}


//IRRegisterAllocator

void IRRegisterAllocatorVisitor::allocateRegister(IRProgram &irProgram) {
}

void IRRegisterAllocatorVisitor::visit(Const &c) {
}

void IRRegisterAllocatorVisitor::visit(Load &load) {
}

void IRRegisterAllocatorVisitor::visit(Store &store) {
}

void IRRegisterAllocatorVisitor::visit(Binary &binary) {
}

void IRRegisterAllocatorVisitor::visit(Unary &unary) {
}

void IRRegisterAllocatorVisitor::visit(Label &label) {
}

void IRRegisterAllocatorVisitor::visit(Jump &jump) {
}

void IRRegisterAllocatorVisitor::visit(Branch &branch) {
}

void IRRegisterAllocatorVisitor::visit(BranchZero &branchZero) {
}

void IRRegisterAllocatorVisitor::visit(CallIR &callIR) {
}

void IRRegisterAllocatorVisitor::visit(Return &r) {
}
