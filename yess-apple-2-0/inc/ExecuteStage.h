#include "PipeRegArray.h"
#include "Stage.h"

#ifndef EXECUTESTAGE_H
#define EXECUTESTAGE_H
class ExecuteStage: public Stage
{
   private:
      //TODO: provide declarations for new methods
      uint64_t getALUA(PipeReg * ereg);
      uint64_t getALUB(PipeReg * ereg);
      uint64_t getALUFUN(PipeReg * ereg);
      bool setCC(PipeReg * ereg, PipeReg * mreg, PipeReg * wreg);
      uint64_t getDSTE(PipeReg * ereg);
      void CClogic(PipeReg * ereg, uint64_t aluA, uint64_t aluB, uint64_t valE);
      uint64_t ALUlogic(int32_t ALUfun, uint64_t ALUa, uint64_t ALUb);
      bool cond(uint64_t icode, uint64_t ifun);
      bool calculateControlSignals(PipeReg * wreg);
      bool M_bubble;
   public:
      //These are the only methods called outside of the class
      bool doClockLow(PipeRegArray * pipeRegs);
      void doClockHigh(PipeRegArray * pipeRegs);
      void setMinput(PipeReg * mreg, uint64_t stat, uint64_t icode, 
                             uint64_t cnd, uint64_t valE, uint64_t valA,
                             uint64_t dstE, uint64_t dstM);
};
#endif