#include "PipeRegArray.h"
#include "PipeReg.h"
#include "Stage.h"

#ifndef FETCHSTAGE_H
#define FETCHSTAGE_H
class FetchStage: public Stage
{
   private:
      //TODO: provide declarations for new methods
      
      void setDInput(PipeReg * dreg, uint64_t stat, uint64_t icode, uint64_t ifun, 
                     uint64_t rA, uint64_t rB,
                     uint64_t valC, uint64_t valP);
      uint64_t selectPC(PipeReg * freg, PipeReg * mreg, PipeReg * wreg);
      bool need_regids(int32_t f_icode);
      bool need_valC(int32_t f_icode);
      uint64_t PredictPC(int32_t f_icode, uint64_t f_valC, uint64_t f_valP);
      uint64_t PCincrement(uint64_t f_pc, bool x1, bool x2);
      uint64_t getValC(uint32_t f_pc, bool needValC, bool needRegId);
      void getRegIds(uint32_t f_pc, bool needRegId, uint64_t &rA, uint64_t &rB);
      bool getFStall(PipeReg * ereg, PipeReg * dreg, PipeReg * mreg,uint64_t stageA, uint64_t stageB);
      bool getDStall(PipeReg * ereg, uint64_t stageA, uint64_t stageB);
      bool getDBubble(PipeReg * ereg, PipeReg * mreg, PipeReg * dreg, uint64_t e_Cnd);
      bool F_stall;
      bool D_stall;
      bool D_bubble;
   public:
      //These are the only methods called outside of the class
      bool doClockLow(PipeRegArray * pipeRegs);
      void doClockHigh(PipeRegArray * pipeRegs); 
      uint64_t getFStat(bool instr_valid, uint64_t fIcode, bool mem_error);
      bool isInstValid(uint64_t fIcode);
};
#endif
