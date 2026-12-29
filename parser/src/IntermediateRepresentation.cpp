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

void printLR(bool label, size_t no) {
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
    printLR(false, unary.destinationReg);
    std::cout << " = " <<getUnaryOperator(unary.unaryOp);
    printLR(false, unary.operandReg);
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
    printLR(false, branch.leftOperandReg);
    std::cout << " " << getBinaryOperator(branch.comparison) << " ";
    printLR(false, branch.rightOperandReg);
    std::cout << " ";
    printLR(true, branch.target);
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

void IRRegisterAllocatorVisitor::allocateRegisters(IRProgram &irProgram) {
    for (const auto& IRFunction : irProgram.IRFunctions) {

        currLine = 0;
        virtualRegMap.clear(); //clear the temp map
        for (const auto& instruction : IRFunction->instructions) {
            instruction->accept(*this);
            currLine++;
        }
        //TODO: process and move data into IRFunction

    }
}

void IRRegisterAllocatorVisitor::addRegEntry(size_t reg) {
    if (reg == 0) {
        return; // ignore v0, these are reserved for non-existent virtual regs (in non-assignment Calls and void Return)
    }

    auto iter = virtualRegMap.find(reg);
    if (iter != virtualRegMap.end()) {
        //found, append
        iter->second.end = currLine;
    }
    else {
        //not found, add
        VirtualRegOrderMD tempMD = {reg, currLine, currLine};
        virtualRegMap.emplace(reg, tempMD);
    }
}


void IRRegisterAllocatorVisitor::printRegMap() {
    for (const auto& pair : virtualRegMap ) {
        printLR(false, pair.first);
        std::cout << " : " << pair.second.start << " - " << pair.second.end;
        std::cout << std::endl;
    }
}



void IRRegisterAllocatorVisitor::visit(Const &c) {
    addRegEntry(c.destinationReg);
}

void IRRegisterAllocatorVisitor::visit(Load &load) {
    addRegEntry(load.destinationReg);
}

void IRRegisterAllocatorVisitor::visit(Store &store) {
    addRegEntry(store.sourceReg);
}

void IRRegisterAllocatorVisitor::visit(Binary &binary) {
    addRegEntry(binary.destinationReg);
    addRegEntry(binary.leftOperandReg);
    addRegEntry(binary.rightOperandReg);
}

void IRRegisterAllocatorVisitor::visit(Unary &unary) {
    addRegEntry(unary.destinationReg);
    addRegEntry(unary.operandReg);
}

void IRRegisterAllocatorVisitor::visit(Label &label) {
   //do nothing uses labels
}

void IRRegisterAllocatorVisitor::visit(Jump &jump) {
    //do nothing, uses labels
}

void IRRegisterAllocatorVisitor::visit(Branch &branch) {
    addRegEntry(branch.leftOperandReg);
    addRegEntry(branch.rightOperandReg);
}

void IRRegisterAllocatorVisitor::visit(BranchZero &branchZero) {
    addRegEntry(branchZero.sourceReg);
}

void IRRegisterAllocatorVisitor::visit(CallIR &callIR) {
    addRegEntry(callIR.destinationReg);
    for (const auto& argReg : callIR.argRegs) {
            addRegEntry(argReg);
        }

}

void IRRegisterAllocatorVisitor::visit(Return &r) {
    addRegEntry(r.sourceReg);
}
