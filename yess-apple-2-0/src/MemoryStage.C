#include "PipeRegArray.h"
#include "MemoryStage.h"
#include "Status.h"
#include "W.h"
#include "M.h"
#include "Instruction.h"
#include "Memory.h"

/*
 * doClockLow
 *
 * Performs the Fetch stage combinational logic that is performed when
 * the clock edge is low.
 *
 * @param: pipeRegs - array of the pipeline register 
                      (F, D, E, M, W instances)
 */
bool MemoryStage::doClockLow(PipeRegArray * pipeRegs)
{
   PipeReg * mreg = pipeRegs -> getMemoryReg();
   PipeReg * wreg = pipeRegs -> getWritebackReg();
   bool error = false;
   uint64_t mstat = mreg -> get(M_STAT);
   uint64_t icode = mreg -> get(M_ICODE);
   uint64_t valE = mreg -> get(M_VALE);
   uint64_t valM = 0;
   uint64_t dstE = mreg -> get(M_DSTE);
   uint64_t dstM = mreg -> get(M_DSTM);
   if (memRead(mreg))
   {
     valM = Stage::mem->getLong(getMemAddr(mreg), error);
   }
   Stage::m_valM = valM;
   if (memWrite(mreg))
   {
      Stage::mem->putLong(mreg->get(M_VALA), getMemAddr(mreg), error);
   }
   if(error)
   {
      mstat = Status::SADR;
   }
   else
   {
      mstat = mreg->get(M_STAT);
   }
   Stage::m_stat = mstat;
   setWinput(wreg, mstat, icode, valE, valM, dstE, dstM);
   return error;
}

/* doClockHigh
 *
 * applies the appropriate control signal to the F
 * and D register intances
 * 
 * @param: pipeRegs - array of the pipeline register (F, D, E, M, W instances)
*/
void MemoryStage::doClockHigh(PipeRegArray * pipeRegs)
{
   PipeReg * wreg = pipeRegs -> getWritebackReg();
   wreg -> normal();
}
/*
* Sets the input to the WriteBack stage.
*/
void MemoryStage::setWinput(PipeReg * wreg, uint64_t stat, uint64_t icode, 
                            uint64_t valE, uint64_t valM, uint64_t dstE, 
                            uint64_t dstM)
{
      wreg -> set(W_STAT, stat);
      wreg -> set(W_ICODE, icode);
      wreg -> set(W_VALE, valE);
      wreg -> set(W_VALM, valM);
      wreg -> set(W_DSTE, dstE);
      wreg -> set(W_DSTM, dstM);
}

/*
* Returns the memory address of valE and valA.
*/
uint64_t MemoryStage::getMemAddr(PipeReg * mreg)
{
   switch(mreg->get(M_ICODE))
   {
      case Instruction::IRMMOVQ:
      case Instruction::IPUSHQ:
      case Instruction::ICALL:
      case Instruction::IMRMOVQ:
         return mreg->get(M_VALE);
      case Instruction::IPOPQ:
      case Instruction::IRET:
         return mreg->get(M_VALA);
      default:
         return 0;
   }
}

/*
* Returns if the instruction needs to read from memory.
*/
bool MemoryStage::memRead(PipeReg * mreg)
{
   switch(mreg->get(M_ICODE))
   {
      case Instruction::IMRMOVQ:
      case Instruction::IPOPQ:
      case Instruction::IRET:
         return true;
      default:
         return false;
   }
}

/*
* returns if the instruction needs to write to memory.
*/
bool MemoryStage::memWrite(PipeReg * mreg)
{
   switch(mreg->get(M_ICODE))
   {
      case Instruction::IRMMOVQ:
      case Instruction::IPUSHQ:
      case Instruction::ICALL:
         return true;
      default:
         return false;
   }
}