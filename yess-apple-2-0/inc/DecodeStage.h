#include "PipeRegArray.h"
#include "Stage.h"

#ifndef DECODESTAGE_H
#define DECODESTAGE_H
class DecodeStage: public Stage
{
   private:
      //TODO: provide declarations for new methods 
      uint64_t getDSrcA(PipeReg * dreg);
      uint64_t getDSrcB(PipeReg * dreg);     
      uint64_t getDDstE(PipeReg * dreg);     
      uint64_t getDDstM(PipeReg * dreg);
      uint64_t getDvalA(PipeReg * dreg, PipeReg * ereg, PipeReg * mreg, PipeReg * wreg, uint64_t srcA);
      uint64_t getDvalB(PipeReg * dreg, PipeReg * ereg, PipeReg * mreg, PipeReg * wreg, uint64_t srcB);
      bool E_bubble;
      bool calculateCC(PipeReg * ereg, uint64_t dsrcA, uint64_t dsrcB);
   public:
      //These are the only methods called outside of the class
      bool doClockLow(PipeRegArray * pipeRegs);
      void doClockHigh(PipeRegArray * pipeRegs);
      void setEInput(PipeReg * ereg, uint64_t stat, uint64_t icode,
                           uint64_t ifun, uint64_t valC, uint64_t valA,
                           uint64_t valB, uint64_t dstE, uint64_t dstM, uint64_t srcA, 
                           uint64_t srcB);
     
};
#endif
