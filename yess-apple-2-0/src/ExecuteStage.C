#include "PipeRegArray.h"
#include "ExecuteStage.h"
#include "Memory.h"
#include "RegisterFile.h"
#include "PipeReg.h"
#include "M.h"
#include "E.h"
#include "W.h"
#include "Instruction.h"
#include "Tools.h"
#include "Status.h"


/*
 * doClockLow
 *
 * Performs the Fetch stage combinational logic that is performed when
 * the clock edge is low.
 *
 * @param: pipeRegs - array of the pipeline register 
                      (F, D, E, M, W instances)
 */
bool ExecuteStage::doClockLow(PipeRegArray * pipeRegs)
{
   PipeReg * ereg = pipeRegs -> getExecuteReg();
   PipeReg * mreg = pipeRegs -> getMemoryReg();
   PipeReg * wreg = pipeRegs->getWritebackReg();
   uint64_t icode = ereg -> get(E_ICODE);
   uint64_t valA = ereg -> get(E_VALA);
   Stage::e_dstE = getDSTE(ereg);
   bool error = false;
   uint64_t ifun = ereg->get(E_IFUN);
   Stage::e_valE = ALUlogic(getALUFUN(ereg), getALUA(ereg), getALUB(ereg));
   if (setCC(ereg, mreg, wreg))
   {
      CClogic(ereg, getALUA(ereg), getALUB(ereg), Stage::e_valE); 
   }
   Stage::e_Cnd = cond(icode, ifun);
   M_bubble = calculateControlSignals(wreg);
   setMinput(mreg, ereg->get(E_STAT), icode, Stage::e_Cnd,
             Stage::e_valE, valA, Stage::e_dstE, ereg->get(E_DSTM));
   return error;
}

/* doClockHigh
 *
 * applies the appropriate control signal to the E
 * and M register intances
 * 
 * @param: pipeRegs - array of the pipeline register (F, D, E, M, W instances)
*/
void ExecuteStage::doClockHigh(PipeRegArray * pipeRegs)
{
   
   PipeReg * mreg = pipeRegs -> getMemoryReg();
   if (M_bubble)
   {
      ((M *)mreg)->bubble();
   }
   else
   {
      mreg -> normal();
   }
}

/*
* Sets the input for the Memory register.
*/
void ExecuteStage::setMinput(PipeReg * mreg, uint64_t stat, uint64_t icode, 
                             uint64_t cnd, uint64_t valE, uint64_t valA,
                             uint64_t dstE, uint64_t dstM)
{
   mreg -> set(M_STAT, stat);
   mreg -> set(M_ICODE, icode);
   mreg -> set(M_CND, cnd);
   mreg -> set(M_VALE, valE);
   mreg -> set(M_VALA, valA);
   mreg -> set(M_DSTE, dstE);
   mreg -> set(M_DSTM, dstM);
}

/*
* Returns aluA for math operations
*/
uint64_t ExecuteStage::getALUA(PipeReg * ereg)
{
   uint64_t aluA = 0;
   switch (ereg->get(E_ICODE))
   {
      case Instruction::IRRMOVQ:
      case Instruction::IOPQ:
         return ereg->get(E_VALA);
      case Instruction::IIRMOVQ:
      case Instruction::IRMMOVQ:
      case Instruction::IMRMOVQ:
      case Instruction::IADDQ:
         return ereg->get(E_VALC);
      case Instruction::ICALL:
      case Instruction::IPUSHQ:
         return -8;
      case Instruction::IRET:
      case Instruction::IPOPQ:
         return 8;
      default:
         return aluA;
   }
}

/*
* Returns aluB for math operations in the ALU.
*/
uint64_t ExecuteStage::getALUB(PipeReg * ereg)
{
   uint64_t aluB = 0;
   switch(ereg->get(E_ICODE))
   {
      case Instruction::IRMMOVQ:
      case Instruction::IMRMOVQ:
      case Instruction::IOPQ:
      case Instruction::ICALL:
      case Instruction::IPUSHQ:
      case Instruction::IRET:
      case Instruction::IPOPQ:
      case Instruction::IADDQ:
         return ereg->get(E_VALB);
      case Instruction::IRRMOVQ:
      case Instruction::IIRMOVQ:
         return 0;
      default:
         return aluB;
   }
}

/*
* Returns the function for the alu, or add.
*/
uint64_t ExecuteStage::getALUFUN(PipeReg * ereg)
{
   switch(ereg->get(E_ICODE))
   {
      case Instruction::IOPQ:
         return ereg->get(E_IFUN);
      default:
         return Instruction::ADDQ;
   }
}

/*
* Returns the need to set the condition codes if the instruction is an operation
* relies on it.
*/
bool ExecuteStage::setCC(PipeReg * ereg, PipeReg * mreg, PipeReg * wreg)
{
   if (ereg->get(E_ICODE) == Instruction::IOPQ ||  ereg->get(E_ICODE) == Instruction::IADDQ)
   {
      if (Stage::m_stat == Status::SADR ||
         Stage::m_stat == Status::SINS ||
         Stage::m_stat == Status::SHLT)
      {
         return false;
      }
      if (wreg->get(W_STAT) == Status::SADR ||
         wreg->get(W_STAT) == Status::SINS ||
         wreg->get(W_STAT) == Status::SHLT)
      {
         return false;
      }
      return true;
   }
   return false;
}

/*
* Returns dstE.
*/
uint64_t ExecuteStage::getDSTE(PipeReg * ereg)
{
   uint64_t dstE = ereg->get(E_DSTE);
   if((ereg->get(E_ICODE) == Instruction::IRRMOVQ) && 
      !(cond(ereg->get(E_ICODE), ereg->get(E_IFUN))))
   {
      dstE = RegisterFile::RNONE;
   }
   Stage::e_dstE = dstE;
   return dstE;
}

/*
* The logic behind the condition codes
* sets zero, sign, and overflow flags if necessary
*/
void ExecuteStage::CClogic(PipeReg * ereg, uint64_t aluA, uint64_t aluB, uint64_t valE)
{
   bool error = false;
   uint64_t eIfun = getALUFUN(ereg);
   Stage::cc->setConditionCode(0, ConditionCodes::OF, error);
   Stage::cc->setConditionCode(0, ConditionCodes::ZF, error);
   Stage::cc->setConditionCode(0, ConditionCodes::SF, error);
   
   if((eIfun == Instruction::ADDQ) && Tools::addOverflow(aluA, aluB))
   {
      Stage::cc->setConditionCode(1, ConditionCodes::OF, error);
   }
   else if(eIfun == Instruction::SUBQ && Tools::subOverflow(aluA, aluB))
   {
      Stage::cc->setConditionCode(1, ConditionCodes::OF, error);
   }
   if (valE == 0)
   {
      Stage::cc->setConditionCode(1, ConditionCodes::ZF, error);
   }
   if (Tools::sign(valE) == 1)
   {
     Stage::cc->setConditionCode(1, ConditionCodes::SF, error); 
   }
}

/*
* Returns the value of the ALU instruction.
*/
uint64_t ExecuteStage::ALUlogic(int32_t ALUfun, uint64_t ALUa, uint64_t ALUb)
{   
  switch(ALUfun)
  {
      case Instruction::ADDQ:
      case Instruction::IADDQ:
         return ALUa + ALUb;
      case Instruction::SUBQ:
         return ALUb - ALUa;
      case Instruction::XORQ:
         return ALUa ^ ALUb;
      case Instruction::ANDQ:
         return ALUa & ALUb;
      default:
         //made it return 0 instead of just break so the compiler will stop yelling at me
         return 0;
  }
}

/*
* The logic to set the e_Cnd.
*/
bool ExecuteStage::cond(uint64_t icode, uint64_t ifun)
{
   bool error = false;
   bool e_Cnd = false;
   uint64_t sf = Stage::cc->getConditionCode(7, error);
   uint64_t zf = Stage::cc->getConditionCode(2, error);
   uint64_t of = Stage::cc->getConditionCode(3, error);
   if (!(icode == Instruction::IJXX || icode == Instruction::ICMOVXX))
   {
      return 0;
   }
   else
   {
      switch (ifun)
      {
         case Instruction::UNCOND:
            e_Cnd = true;
            break;
         case Instruction::LESSEQ:
            e_Cnd = (sf ^ of) || zf;
            break;
         case Instruction::LESS:
            e_Cnd = (sf ^ of);
            break;
         case Instruction::EQUAL:
            e_Cnd = zf;
            break;
         case Instruction::NOTEQUAL:
            e_Cnd = !zf;
            break;
         case Instruction::GREATER:
            e_Cnd = !(sf ^ of) && !zf;
            break;
         case Instruction::GREATEREQ:
            e_Cnd = !(sf ^ of);
            break;
      }
   } 
   return e_Cnd;
}

/**
 * Sets our status based on mstat or w stat
 */
bool ExecuteStage::calculateControlSignals(PipeReg * wreg)
{
   uint64_t mStat = Stage::m_stat;
   switch(mStat)
   {
      case Status::SADR:
      case Status::SINS:
      case Status::SHLT:
         return true;
   }
   switch(wreg->get(W_STAT))
   {
      case Status::SADR:
      case Status::SINS:
      case Status::SHLT:
         return true;
   }
   return false;
}  