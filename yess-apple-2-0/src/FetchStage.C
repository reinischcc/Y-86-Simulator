//TODO add more #includes as you need them
#include <cstdint>
#include "PipeRegArray.h"
#include "PipeReg.h"
#include "Tools.h"
#include "Memory.h"
#include "FetchStage.h"
#include "Instruction.h"
#include "RegisterFile.h"
#include "Status.h"
#include "Stage.h"
#include "F.h"
#include "D.h"
#include "E.h"
#include "M.h"
#include "W.h"

/*
 * doClockLow
 *
 * Performs the Fetch stage combinational logic that is performed when
 * the clock edge is low.
 *
 * @param: pipeRegs - array of the pipeline register 
                      (F, D, E, M, W instances)
 */
bool FetchStage::doClockLow(PipeRegArray * pipeRegs)
{
   PipeReg * freg = pipeRegs->getFetchReg();
   PipeReg * dreg = pipeRegs->getDecodeReg();
   PipeReg * mreg = pipeRegs->getMemoryReg();
   PipeReg * wreg = pipeRegs->getWritebackReg();
   PipeReg * ereg = pipeRegs->getExecuteReg();
   bool mem_error = false;
   uint64_t icode = Instruction::INOP, ifun = Instruction::FNONE;
   uint64_t rA = RegisterFile::RNONE, rB = RegisterFile::RNONE;
   uint64_t valC = 0, valP = 0, stat = Status::SAOK, predPC = 0;
   bool needvalC = false;
   bool needregId = false;

   uint64_t f_pc =  selectPC(freg, mreg, wreg);
   uint8_t opcodeByte = mem->getByte(f_pc, mem_error);
   icode = Tools::getBits(uint64_t(opcodeByte), 4, 7);
   ifun = Tools::getBits(uint64_t(opcodeByte), 0, 3); 
   FetchStage::F_stall = getFStall(ereg, dreg, mreg, Stage::d_srcA, Stage::d_srcB);
   FetchStage::D_stall = getDStall(ereg, Stage::d_srcA, Stage::d_srcB);
   FetchStage::D_bubble = getDBubble(ereg, mreg, dreg, Stage::e_Cnd);
   if(mem_error)
   {
      icode = Instruction::INOP;
      ifun = Instruction::FNONE;
   }
   bool instr_valid = isInstValid(icode);
   stat = getFStat(instr_valid, icode, mem_error);
   needvalC = need_valC(icode);
   needregId = need_regids(icode);
   valC = getValC(f_pc, needvalC, needregId);
   getRegIds(f_pc, needregId, rA, rB);
   valP = PCincrement(f_pc, needvalC, needregId); 

   predPC = PredictPC(icode, valC, valP);  

   freg->set(F_PREDPC, predPC);

   setDInput(dreg, stat, icode, ifun, rA, rB, valC, valP);
   return false;
}

/* doClockHigh
 *
 * applies the appropriate control signal to the F
 * and D register intances
 * 
 * @param: pipeRegs - array of the pipeline register (F, D, E, M, W instances)
*/
void FetchStage::doClockHigh(PipeRegArray * pipeRegs)
{
   PipeReg * freg = pipeRegs->getFetchReg();  
   PipeReg * dreg = pipeRegs->getDecodeReg();
   if (!FetchStage::F_stall)
   {
      freg->normal();
   }
   if(FetchStage::D_bubble)
   {
      ((D *)dreg)->bubble();
   }
   else if(!FetchStage::D_stall)
   {
      dreg->normal();
   }
}

/* setDInput
 * provides the input to potentially be stored in the D register
 * during doClockHigh
 *
 * @param: dreg - pointer to the D register instance
 * @param: stat - value to be stored in the stat pipeline register within D
 * @param: icode - value to be stored in the icode pipeline register within D
 * @param: ifun - value to be stored in the ifun pipeline register within D
 * @param: rA - value to be stored in the rA pipeline register within D
 * @param: rB - value to be stored in the rB pipeline register within D
 * @param: valC - value to be stored in the valC pipeline register within D
 * @param: valP - value to be stored in the valP pipeline register within D
*/
void FetchStage::setDInput(PipeReg * dreg, uint64_t stat, uint64_t icode,
                           uint64_t ifun, uint64_t rA, uint64_t rB,
                           uint64_t valC, uint64_t valP)
{
   dreg->set(D_STAT, stat);
   dreg->set(D_ICODE, icode);
   dreg->set(D_IFUN, ifun);
   dreg->set(D_RA, rA);
   dreg->set(D_RB, rB);
   dreg->set(D_VALC, valC);
   dreg->set(D_VALP, valP);
}
/*
* returns the correct PC address.
*/
uint64_t FetchStage::selectPC(PipeReg * freg, PipeReg * mreg, PipeReg * wreg)
{
   uint64_t M_icode = mreg -> get(M_ICODE);
   uint64_t M_Cnd = mreg -> get(M_CND);
   uint64_t f_pc = freg -> get(F_PREDPC);
   if (M_icode == Instruction::IJXX && !(M_Cnd))
   {
      f_pc = mreg -> get(M_VALA);
   }
   else if (wreg -> get(W_ICODE) == Instruction::IRET)
   {
      f_pc = wreg -> get(W_VALM);
   }
   return f_pc;  
}
/*
* If you need regID, returns true.
*/
bool FetchStage::need_regids(int32_t f_icode)
{
   switch(f_icode)
   {
      case Instruction::IRRMOVQ:
      case Instruction::IOPQ:
      case Instruction::IPUSHQ:
      case Instruction::IPOPQ:
      case Instruction::IIRMOVQ:
      case Instruction::IRMMOVQ:
      case Instruction::IMRMOVQ:
      case Instruction::IADDQ:
         return true;
      default:
         return false;
   }
}
/*
* Returns true result if you need valC.
*/
bool FetchStage::need_valC(int32_t f_icode)
{
   switch(f_icode)
   {
      case Instruction::IIRMOVQ:
      case Instruction::IRMMOVQ:
      case Instruction::IMRMOVQ:
      case Instruction::IJXX:
      case Instruction::ICALL:
      case Instruction::IADDQ:
         return true;
      default:
         return false;
   }

}
/*
* Returns the predicted PC value.
*/
uint64_t FetchStage::PredictPC(int32_t f_icode, uint64_t f_valC, uint64_t f_valP)
{
   switch(f_icode)
   {
      case Instruction::IJXX:
      case Instruction::ICALL:
         return f_valC;
      default:
         return f_valP;
   }
}
/*
* Returns how much you need to incrememnt the PC by.
 */
uint64_t FetchStage::PCincrement(uint64_t f_pc, bool needvalc, bool needreg)
{
   uint64_t length = 1;
   if(needvalc == true)
   {
      length = 8 + length;
   }
   if(needreg == true)
   {
      length = 1 + length;
   }
   
   return length + f_pc;
}

/*
* Sets the values of rA and rB.
*/
void FetchStage::getRegIds(uint32_t f_pc, bool needRegId, uint64_t &rA, uint64_t &rB)
{
   if(needRegId)
   {
      uint8_t regByte = mem->getByte(f_pc + 1, needRegId);
      rA = Tools::getBits(uint64_t(regByte), 4, 7);
      rB = Tools::getBits(uint64_t(regByte), 0, 3);
   }
}
/*
* Returns valC value.
*/
uint64_t FetchStage::getValC(uint32_t f_pc, bool needValC, bool needRegId)
{
   uint32_t address = f_pc + 1;
   bool flag = false;
   uint64_t ret = 0;
   if(needRegId)
   {
      address++;
   }
   if(needValC)
   {
      uint8_t bytes[8];
      for(int i = 0; i < 8; i++)
      {
         bytes[i] = mem->getByte(address, flag);
         address++;
      }
      ret = Tools::buildLong(bytes);
   }
   return ret;
}

/**
 * Returns a boolean to set the stat variable.
 */
bool FetchStage::isInstValid(uint64_t fIcode)
{
   switch(fIcode)
   {
      case Instruction::INOP:
      case Instruction::IHALT:
      case Instruction::IRRMOVQ:
      case Instruction::IIRMOVQ:
      case Instruction::IRMMOVQ:
      case Instruction::IMRMOVQ:
      case Instruction::IOPQ:
      case Instruction::IJXX:
      case Instruction::ICALL:
      case Instruction::IRET:
      case Instruction::IPUSHQ:
      case Instruction::IPOPQ:
      case Instruction::IADDQ:
         return true;
      default:
         return false;
   }
}

/**
 * Returns the status of the instruction
 */
uint64_t FetchStage::getFStat(bool instr_valid, uint64_t fIcode, bool mem_error)
{
   if(mem_error)
   {
      return Status::SADR;
   }
   else if(!instr_valid)
   {
      return Status::SINS;
   }
   else if(fIcode == Instruction::IHALT)
   {
      return Status::SHLT;
   }
   else
   {
      return Status::SAOK;
   }
}

/**
 * Returns wether we need to stall Fetch or not.
 */
bool FetchStage::getFStall(PipeReg * ereg, PipeReg * dreg, PipeReg * mreg,uint64_t stageA, uint64_t stageB)
{
   uint64_t fstall = false;
   if (ereg->get(E_ICODE) == Instruction::IMRMOVQ || ereg->get(E_ICODE) == Instruction::IPOPQ)
   {
      if (ereg->get(E_DSTM) == stageA|| ereg->get(E_DSTM) == stageB)
      {
         fstall = true;
      }
   }
   if(dreg->get(D_ICODE) == Instruction::IRET || ereg->get(E_ICODE) == Instruction::IRET || mreg->get(M_ICODE) == Instruction::IRET)
   {
      fstall = true;
   }
   return fstall;
}
/**
 * Figures out if we need to stall Decode.
 */
bool FetchStage::getDStall(PipeReg * ereg, uint64_t stageA, uint64_t stageB)
{
   uint64_t dstall = false;
   if (ereg->get(E_ICODE) == Instruction::IMRMOVQ || ereg->get(E_ICODE) == Instruction::IPOPQ)
   { 
      if (ereg->get(E_DSTM) == stageA || ereg->get(E_DSTM) == stageB)
      {
         dstall = true;
      }
   }
   return dstall;
}

/**
 * Returns true if you need to bubble decode.
 */
bool FetchStage::getDBubble(PipeReg * ereg, PipeReg * mreg, PipeReg * dreg, uint64_t e_Cnd)
{
   if(ereg->get(E_ICODE) == Instruction::IJXX && !e_Cnd)
   {
      return true;
   }
   else if (!((ereg->get(E_ICODE) == Instruction::IMRMOVQ || ereg->get(E_ICODE) == Instruction::IPOPQ) && 
            (ereg->get(E_DSTM) == Stage::d_srcA || ereg->get(E_DSTM) == Stage::d_srcB)) &&
            (Instruction::IRET == dreg->get(D_ICODE) || Instruction::IRET == ereg->get(E_ICODE) || Instruction::IRET == mreg->get(M_ICODE)))
   {
      return true;
   }
   else
   {
      return false;
   }
}