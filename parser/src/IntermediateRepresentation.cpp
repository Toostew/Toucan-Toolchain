//
// Created by tooka on 27/12/2026.
//

#include "IntermediateRepresentation.h"

#include <algorithm>

#include "Visitor.h"

void IRPrintVisitor::printIR(IRFunction &irFunction) {

        currLine = 0;
        std::cout << "Function: " << irFunction.functionName << "    frame size: "<< irFunction.astFunction->frameSize<<std::endl;
        indent++;
        for (const auto& instruction : irFunction.instructions) {
            instruction->accept(*this);
        }
        indent--;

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

void IRPrintVisitor::printLinNum() {
    std::cout << currLine << ")";
}


void IRPrintVisitor::visit(Const &c) {
    printLinNum();
    currLine++;
    printIndent();
    printLR(false, c.destinationReg);
    std::cout << " = const " << c.value << std::endl;
}

void IRPrintVisitor::visit(Load &load) {
    printLinNum();
    currLine++;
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
    printLinNum();
    currLine++;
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
    printLinNum();
    currLine++;
    printIndent();
    printLR(false, binary.destinationReg);
    std::cout << " = ";
    printLR(false, binary.leftOperandReg);
    std::cout << " " << getBinaryOperator(binary.binaryOp) << " ";
    printLR(false, binary.rightOperandReg);
    std::cout << std::endl;
}

void IRPrintVisitor::visit(Unary &unary) {
    printLinNum();
    currLine++;
    printIndent();
    printLR(false, unary.destinationReg);
    std::cout << " = " <<getUnaryOperator(unary.unaryOp);
    printLR(false, unary.operandReg);
    std::cout << std::endl;
}

void IRPrintVisitor::visit(Label &label) {
    printLinNum();
    currLine++;
    printLR(true, label.label);
    std::cout << ": " << std::endl;
    //indent here supposedly
}

void IRPrintVisitor::visit(Jump &jump) {
    printLinNum();
    currLine++;
    printIndent();
    std::cout << "Jump ";
    printLR(true, jump.target);
    std::cout << std::endl;
}

void IRPrintVisitor::visit(Branch &branch) {
    printLinNum();
    currLine++;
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
    printLinNum();
    currLine++;
    printIndent();
    std::cout << "BranchZero ";
    printLR(false, branchZero.sourceReg);
    std::cout << " ";
    printLR(true, branchZero.target);
    std::cout << std::endl;
}

void IRPrintVisitor::visit(CallIR &callIR) {
    printLinNum();
    currLine++;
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
    printLinNum();
    currLine++;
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

        virtualRegOrder.clear(); //clear vector
        virtualRegOrder.resize(IRFunction->maxReg + 1); //resize to function, +1 since we ignore V0 at index 0, since maxReg is 0 inclusive


        currLine = 0;
        callRegLines.clear();
        for (const auto& instruction : IRFunction->instructions) {
            instruction->accept(*this);
            currLine++;
        }
        //check every element, aside from 0, none must be empty
        IRFunction->virtualRegOrder.clear();
        IRFunction->virtualRegOrder.resize(virtualRegOrder.size());
        for (size_t i = 1; i < virtualRegOrder.size(); i++) { //do not copy reg index 0, v0
            if (virtualRegOrder[i].has_value()) {
                IRFunction->virtualRegOrder[i] = virtualRegOrder[i].value();
            } else {
                std::cerr << "Virtual Reg Copy error!" << std::endl; //TODO: consolidate into proper error
            }
        }
        std::sort(IRFunction->virtualRegOrder.begin(), IRFunction->virtualRegOrder.end(),[](const VirtualRegOrderMD& a, const VirtualRegOrderMD& b) {
            if (a.start != b.start) {
                return a.start < b.start;
            } else {
                return a.virtualReg < b.virtualReg;
            }

        });

        regTempMapping(*IRFunction);
        setStackFrameSizes(irProgram);
    }
}

//add
void IRRegisterAllocatorVisitor::addRegEntry(size_t reg) {
    if (reg == 0) {
        return; // ignore v0, these are reserved for non-existent virtual regs (in non-assignment Calls and void Return)
    }

    auto& tempMD = virtualRegOrder[reg];
    if (tempMD.has_value()) {
        //already populated, must append
        tempMD->end = currLine;
    } else {
        //not populated
        virtualRegOrder[reg] = VirtualRegOrderMD{reg, currLine, currLine};
    }



}

void IRRegisterAllocatorVisitor::regTempMapping(IRFunction &irFunction) {
    std::vector<size_t> availableTemps = {0,1,2,3,4}; //temp/scratch registers, t0 - t4
    std::vector<ActiveRegMD> activeRegs;

    size_t spillNum = 0;




    size_t currCall = 0;
    for (const auto& vReg : irFunction.virtualRegOrder) {

        while (currCall < callRegLines.size() && callRegLines.at(currCall) <= vReg.start) {
            //every value in activeRegs will be clobbered, must save

            std::vector<size_t> tempVec;
            for (const auto& activeReg : activeRegs) {
                if (activeReg.end > callRegLines.at(currCall)) {
                    tempVec.push_back(activeReg.virtualReg);
                }

            }
            irFunction.clobberedRegMap.emplace(callRegLines.at(currCall),std::move(tempVec));

            currCall++;
        }



        //check all activeRegs, free dead regs
        for (auto it = activeRegs.begin(); it != activeRegs.end();) {
            if (it->end <= vReg.start) {
                availableTemps.push_back(it->tempReg);
                it = activeRegs.erase(it);
            } else {
                ++it; //advance iterator
            }
        }




        if (!availableTemps.empty()) {
            //temps available, vulnerable to calls.
            size_t tempReg = availableTemps.back(); //claim an available register
            availableTemps.pop_back();
            activeRegs.push_back(ActiveRegMD{vReg.virtualReg, tempReg, vReg.start, vReg.end});
            irFunction.tempRegMap.emplace(vReg.virtualReg,TempRegMapMD{false,tempReg});


        } else {
            //no available temps, regs are spilled into memory, hence naturally immune to clobber by Call
            irFunction.spilledRegs.push_back(std::pair<size_t,size_t>(vReg.virtualReg, spillNum));
            irFunction.tempRegMap.emplace(vReg.virtualReg,TempRegMapMD{true,spillNum});
            spillNum++;
        }

    }
    irFunction.spillCount = spillNum; //set the function spillcount
    //use the spillcount to determine the location for saveBaseOffset in FunctionFrame
    irFunction.astFunction->function_frame.saveBaseOffset = irFunction.astFunction->function_frame.currOffset + (DATA_BYTES*irFunction.spillCount);
}

//create the final stack frame layout for all functions
void IRRegisterAllocatorVisitor::setStackFrameSizes(IRProgram &irProgram) {
    for (auto& irFunction : irProgram.IRFunctions) {
        size_t maxClobber = 0;
        for (const auto &a : irFunction->clobberedRegMap) {
            maxClobber = a.second.size() > maxClobber ? a.second.size() : maxClobber;
        }

        size_t frameSize = irFunction->astFunction->function_frame.currOffset + (DATA_BYTES*irFunction->spillCount) + (DATA_BYTES*maxClobber);
        irFunction->astFunction->frameSize = ((frameSize + 15) / 16) * 16; //recalculate framesize to be 16-byte aligned
    }
}

void IRRegisterAllocatorVisitor::printStackFrame(IRFunction &irFunction) {

}


void IRRegisterAllocatorVisitor::printTempRegAppearance(IRFunction &irFunction) {
    for (const auto& a : irFunction.tempRegMap) {
        std::cout << "v" << a.first << ": ";
        if (a.second.isSpill) {
            std::cout << "spill" << a.second.tempReg;
        } else {
            //is not a spill
            std::cout << "t" << a.second.tempReg;
        }


        std::cout << std::endl;
    }

}

void IRRegisterAllocatorVisitor::printRegAppearance(IRFunction &irFunction) {
    size_t line = 1;
    for (int i = 1; i < irFunction.virtualRegOrder.size(); i++) {
        const auto& a = irFunction.virtualRegOrder[i];

        std::cout << line << ") ";
        printLR(false,a.virtualReg);
        std:: cout << " : " << a.start << " - " << a.end;

        std::cout << std::endl;
        line++;
    }
}



void IRRegisterAllocatorVisitor::printClobbers(IRFunction &irFunction) {
    for (const auto& a : irFunction.clobberedRegMap) {
        std::cout<< "line "  << a.first << ":" << std::endl;
        for (const auto& vReg : a.second) {
            std::cout << "v" << vReg << std::endl;
        }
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
    callRegLines.push_back(currLine); //this currentLine is a call.

}

void IRRegisterAllocatorVisitor::visit(Return &r) {
    addRegEntry(r.sourceReg);
}


//assembly emitter

void EmitterVisitor::emitInstructions(IRProgram &irProgram) {
    //for each IRFunction, emit it's end instructions

    for (const auto &irFunction : irProgram.IRFunctions) {
        currIRFunction = irFunction.get();
        addInstruction(".text");
        addInstruction(".globl main");

        addInstruction(irFunction->functionName + ":"); //function label

        addPrologue(*irFunction);
        currLine = 0;
        for (const auto& instruction : irFunction->instructions) {
            instruction->accept(*this);
            currLine++;
        }
        addEpilogue(*irFunction);
    }
}



void EmitterVisitor::addInstruction(std::string instruction) {
    finalInstructions.push_back(instruction);
}

//prologue generation for given function
void EmitterVisitor::addPrologue(IRFunction &irFunction) {
    std::string instruction;

    instruction = "addi sp, sp, -" + std::to_string(irFunction.astFunction->frameSize);
    addInstruction(instruction);
    instruction = "sw s0, " + std::to_string(irFunction.astFunction->frameSize - 4); //store old caller s0 as first element in stack frame
    instruction += " (sp)";
    addInstruction(instruction);
    if (irFunction.astFunction->hasCall) {
        // non-leaf function
        instruction = "sw ra, " + std::to_string(irFunction.astFunction->frameSize - 8); //store ra as second element in stack frame
        instruction += " (sp)";
        addInstruction(instruction);
    }
    instruction = "addi s0, sp, " + std::to_string(irFunction.astFunction->frameSize); //reset s0 to contain the old address of sp before it moved down
    addInstruction(instruction);


    //store args in stack
    int argCount = 0;
    for (const auto& param : irFunction.astFunction->function_frame.variableOffset) {
        if (std::holds_alternative<std::string>(param.first)) {
            instruction = "sw a" + std::to_string(argCount) + ", -" + std::to_string(param.second) + "(s0)";
            addInstruction(instruction);
            argCount++;
        }
    }
}

//epilogue generation
//function epilogue naming follows convention of .L<function name>_epilogue
void EmitterVisitor::addEpilogue(IRFunction &irFunction) {
    std::string instruction;
    instruction = ".L" + irFunction.functionName + "_epilogue:"; //label for function epilogue
    addInstruction(instruction);
    if (irFunction.astFunction->hasCall) {
        instruction = "lw ra, -8(s0)";  //restore ra
        addInstruction(instruction);
    }
    instruction = "lw s0, -4(s0)"; //restore s0
    addInstruction(instruction);
    instruction = "addi sp, sp, " + std::to_string(irFunction.astFunction->frameSize); //free stack
    addInstruction(instruction);
    instruction = "ret";
    addInstruction(instruction);
}

//return operand for instructions
std::string EmitterVisitor::getOperandReg(size_t vReg, size_t spillReg) {
    auto iter = currIRFunction->tempRegMap.find(vReg); //find the vReg

    if (iter->second.isSpill) {
        size_t spillNum = iter->second.tempReg;
        size_t offset = (currIRFunction->astFunction->function_frame.currOffset + (4*(spillNum+1)));
        std::string instruction = "lw t" + std::to_string(spillReg) + ", -" + std::to_string(offset) + "(s0)";
        addInstruction(instruction);
        return "t" + std::to_string(spillReg);
    } else {
        //not a spill, valid reg
        return "t" + std::to_string(iter->second.tempReg);
    }
}

//return destination register
std::string EmitterVisitor::getDestination(size_t vReg) {
    auto iter = currIRFunction->tempRegMap.find(vReg);

    if (iter->second.isSpill) {
        return "t5"; //we default as t5
    } else {
        //not a spill
        return "t" + std::to_string(iter->second.tempReg);
    }
}

void EmitterVisitor::saveSpill(size_t vReg) {
    auto iter = currIRFunction->tempRegMap.find(vReg);

    if (iter->second.isSpill) {
        size_t spillNum = iter->second.tempReg;
        size_t offset = (currIRFunction->astFunction->function_frame.currOffset + (4*(spillNum+1)));
        std::string instruction = "sw t5, -" + std::to_string(offset) + "(s0)";
        addInstruction(instruction);
    }
    //if not spill, do nothing
}


size_t EmitterVisitor::getVariableOffset(std::variant<VarDeclarationStatement*, std::string> var) {
    for (const auto &tempVar : currIRFunction->astFunction->function_frame.variableOffset) {
        if (tempVar.first == var) {
            return tempVar.second; //return the offset
        }

    }

}

void EmitterVisitor::visit(Const &c) {
    std::string destinationReg = getDestination(c.destinationReg);
    std::string instruction = "li " + destinationReg + ", " + std::to_string(c.value);
    addInstruction(instruction);
    saveSpill(c.destinationReg);
}

void EmitterVisitor::visit(Load &load) {
    //spills and clobbers are handled elsewhere, this is for explicit loads
    std::string destinationReg = getDestination(load.destinationReg);
    size_t offset = getVariableOffset(load.VariableKey);//find variable offset

    std::string instruction = "lw " + destinationReg + ", -" + std::to_string(offset) + "(s0)";
    addInstruction(instruction);
    saveSpill(load.destinationReg);
}

void EmitterVisitor::visit(Store &store) {
    //spills and clobbers are handled elsewhere, this is for explicit stores
    std::string operandReg = getOperandReg(store.sourceReg, 5);
    size_t offset = getVariableOffset(store.VariableKey);//find variable offset

    std::string instruction = "sw " + operandReg + ", -" + std::to_string(offset) + "(s0)";
    addInstruction(instruction);

}

void EmitterVisitor::visit(Binary &binary) {
    std::string leftOperandReg = getOperandReg(binary.leftOperandReg, 5);
    std::string rightOperandReg = getOperandReg(binary.rightOperandReg, 6);
    std::string destinationReg = getDestination(binary.destinationReg);

    std::string command;
    std::string temp;
    switch (binary.binaryOp) {
        case BinaryOperator::PLUS:
            command = "add";
            break;
        case BinaryOperator::MINUS:
            command = "sub";
            break;
        case BinaryOperator::MULTIPLY:
            command = "mul";
            break;
        case BinaryOperator::DIVIDE:
            command = "div";
            break;
        case BinaryOperator::AND:
            command = "and";
            break;
        case BinaryOperator::OR:
            command = "or";
            break;
        case BinaryOperator::LESSTHAN:
            command = "slt";
            break;
        case BinaryOperator::LESSTHANOREQUAL:
             //flip the order, then NOT
            addInstruction("slt "+ destinationReg + ", " + rightOperandReg + ", " + leftOperandReg);
            addInstruction("xori " + destinationReg + ", " + destinationReg + ", 1");
            goto breakaway;

        case BinaryOperator::EQUAL:
            //xor left and right, then seqz
            addInstruction("xor "+ destinationReg + ", " + leftOperandReg + ", " + rightOperandReg);
            addInstruction("seqz " + destinationReg + ", " + destinationReg);
            goto breakaway;
        case BinaryOperator::MORETHANOREQUAL:
            // slt then NOT
            addInstruction("slt "+ destinationReg + ", " + leftOperandReg + ", " + rightOperandReg);
            addInstruction("xori " + destinationReg + ", " + destinationReg + ", 1");
            goto breakaway;

        case BinaryOperator::MORETHAN:
            //flip the order
            command = "slt";
            temp = leftOperandReg;
            leftOperandReg = rightOperandReg;
            rightOperandReg = temp;
            break;
        case BinaryOperator::NOTEQUAL:
            //xor left and right, then snez
            addInstruction("xor "+ destinationReg + ", " + leftOperandReg + ", " + rightOperandReg);
            addInstruction("snez " + destinationReg + ", " + destinationReg);
            goto breakaway;

    }

    addInstruction(command + " " + destinationReg + ", " + leftOperandReg + ", " + rightOperandReg); //default binary

    breakaway:
    saveSpill(binary.destinationReg);
}

void EmitterVisitor::visit(Unary &unary) {
    std::string instruction;
    std::string operandReg = getOperandReg(unary.operandReg, 5);
    std::string destinationReg = getDestination(unary.destinationReg);
    if (unary.unaryOp == UnaryOperator::NOT) {
        instruction = "xori " + destinationReg + ", " + operandReg + ", 1";
    } else {
        //negative
        instruction = "sub " + destinationReg + ", x0, " + operandReg;
    }
    addInstruction(instruction);
    saveSpill(unary.destinationReg);
}

void EmitterVisitor::visit(Label &label) {
    std::string instruction = ".L" + std::to_string(label.label) + ":";
    addInstruction(instruction);
}

void EmitterVisitor::visit(Jump &jump) {
    std::string instruction = "j .L" + std::to_string(jump.target);
    addInstruction(instruction);
}

void EmitterVisitor::visit(Branch &branch) {
    //save for v2
}

void EmitterVisitor::visit(BranchZero &branchZero) {
    std::string operandReg = getOperandReg(branchZero.sourceReg,5);
    std::string instruction = "beqz " + operandReg+ ", .L" +std::to_string(branchZero.target);
    addInstruction(instruction);
}

void EmitterVisitor::visit(CallIR &callIR) {
    //save clobbers, load args, move return to dest, restore clobbers
    auto iter = currIRFunction->clobberedRegMap.find(currLine);

    //if currLine is found within the clobbered map, that's this call's clobbered regs
    if (iter != currIRFunction->clobberedRegMap.end()) {
        size_t clobberNum = 0;
        for (const auto &a : iter->second) {
            //save every vReg here
            size_t offset = (currIRFunction->astFunction->function_frame.saveBaseOffset) + (4*(clobberNum+1));
            std::string operandReg = getOperandReg(a,5);
            addInstruction("sw " + operandReg + ", -" + std::to_string(offset) + "(s0)");
            clobberNum++;
        }
    }

    //load args, since this is a call it must be a non-leaf
    size_t argNum = 0; //max arg limit of 8
    for (const auto &a : callIR.argRegs) {
        std::string operandReg = getOperandReg(a,5);
        addInstruction("add a" + std::to_string(argNum) + ", " + operandReg + ", x0");
        argNum++;
    }

    //call
    addInstruction("call " +callIR.function->functionName);


    //restore clobbers
    if (iter != currIRFunction->clobberedRegMap.end()) {
        size_t clobberNum = 0;
        for (const auto &a : iter->second) {
            //save every vReg here
            size_t offset = (currIRFunction->astFunction->function_frame.saveBaseOffset) + (4*(clobberNum+1));
            std::string operandReg = getOperandReg(a,5);
            addInstruction("lw " + operandReg + ", -" + std::to_string(offset) + "(s0)");
            clobberNum++;
        }
    }

    //after call, move return value at a0 to dest reg
    if (callIR.destinationReg != 0) {
        std::string destinationReg = getDestination(callIR.destinationReg);
        addInstruction("add " + destinationReg + ", a0, x0");
        saveSpill(callIR.destinationReg);
    }


}

void EmitterVisitor::visit(Return &r) {
    if (r.sourceReg != 0) {
        std::string operandReg = getOperandReg(r.sourceReg, 5);
        addInstruction("add a0, x0, " + operandReg); //copy to return reg, a0
    }
    //no return value, jump to epilogue
    addInstruction("j .L"+ currIRFunction->functionName + "_epilogue");

}
