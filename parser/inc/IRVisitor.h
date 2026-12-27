//
// Created by tooka on 27/12/2026.
//

#ifndef NTR_TOOLCHAIN_IRVISITOR_H
#define NTR_TOOLCHAIN_IRVISITOR_H

#include "IntermediateRepresentation.h"


class IRVisitor {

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




#endif //NTR_TOOLCHAIN_IRVISITOR_H