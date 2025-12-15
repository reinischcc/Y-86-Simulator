#include "PipeRegArray.h"
#include "DecodeStage.h"
#include "Instruction.h"
#include "D.h"
#include "E.h"
#include "Stage.h"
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
bool DecodeStage::doClockLow(PipeRegArray * pipeRegs)
{
   PipeReg * dreg = pipeRegs->getDecodeReg();
   PipeReg * ereg = pipeRegs->getExecuteReg();
   PipeReg * mreg = pipeRegs->getMemoryReg();
   PipeReg * wreg = pipeRegs->getWritebackReg();
   uint64_t stat = dreg->get(D_STAT);
   uint64_t valC = dreg->get(D_VALC), valA = 0, valB = 0;
   //uint64_t valP = 0;
   //uint64_t rA = RegisterFile::RNONE, rB = RegisterFile::RNONE;
   // ^^ I commented these out to make the compiler stop yelling at me about unused variables, can uncomment if needed
   // removing these did not mess the tests up, am I supposed to use these somewhere??
   uint64_t icode = dreg->get(D_ICODE);
   uint64_t ifun = dreg->get(D_IFUN);
   Stage::d_srcA = getDSrcA(dreg);
   Stage::d_srcB = getDSrcB(dreg);
   if(icode == Instruction::IJXX || icode == Instruction::ICALL) 
   {
      valA = dreg->get(D_VALP);
   }
   else
   {
      valA = getDvalA(dreg, ereg, mreg, wreg, Stage::d_srcA);
   }
   valB = getDvalB(dreg, ereg, mreg, wreg, Stage::d_srcB);
   E_bubble = calculateCC(ereg, Stage::d_srcA, Stage::d_srcB);
   setEInput(ereg, stat, icode, ifun, valC, valA, valB, getDDstE(dreg), getDDstM(dreg), Stage::d_srcA, Stage::d_srcB);
   return false;
}

/* doClockHigh
 *
 * applies the appropriate control signal to the F
 * and D register intances
 * 
 * @param: pipeRegs - array of the pipeline register (F, D, E, M, W instances)
*/
void DecodeStage::doClockHigh(PipeRegArray * pipeRegs)
{
   PipeReg * ereg = pipeRegs->getExecuteReg();
   if(E_bubble)
   {
      ((E *)ereg)->bubble();
   }
   else
   {
      ereg->normal();
   }
}
/*
* Sets input to the Execute stage.
*/
void DecodeStage::setEInput(PipeReg * ereg, uint64_t stat, uint64_t icode,
                           uint64_t ifun, uint64_t valC, uint64_t valA,
                           uint64_t valB, uint64_t dstE, uint64_t dstM, uint64_t srcA, 
                           uint64_t srcB)
{
   ereg->set(E_STAT, stat);
   ereg->set(E_ICODE, icode);
   ereg->set(E_IFUN, ifun);
   ereg->set(E_VALC, valC);
   ereg->set(E_VALA, valA);
   ereg->set(E_VALB, valB);
   ereg->set(E_DSTE, dstE);
   ereg->set(E_DSTM, dstM);
   ereg->set(E_SRCA, srcA);
   ereg->set(E_SRCB, srcB);
}
/*
* Returns srcA.
*/
uint64_t DecodeStage::getDSrcA(PipeReg * dreg)
{
   switch(dreg->get(D_ICODE))
   {
      case Instruction::IRRMOVQ:
      case Instruction::IRMMOVQ:
      case Instruction::IOPQ:
      case Instruction::IPUSHQ:
         return dreg->get(D_RA);
      case Instruction::IPOPQ:
      case Instruction::IRET:
         return RegisterFile::rsp;
      default:
         return RegisterFile::RNONE;
   }
}
/*
* Returns srcB.
*/
uint64_t DecodeStage::getDSrcB(PipeReg * dreg)
{
   switch (dreg->get(D_ICODE))
   {
      case Instruction::IOPQ:
      case Instruction::IRMMOVQ:
      case Instruction::IMRMOVQ:
      case Instruction::IADDQ:
         return dreg->get(D_RB);
      case Instruction::IPUSHQ:
      case Instruction::IPOPQ:
      case Instruction::ICALL:
      case Instruction::IRET:
         return RegisterFile::rsp;
      default:
         return RegisterFile::RNONE;
   }
}
/*
* Returns dstE.
*/
uint64_t DecodeStage::getDDstE(PipeReg * dreg)
{
   switch (dreg->get(D_ICODE))
   {
      case Instruction::IRRMOVQ:
      case Instruction::IIRMOVQ:
      case Instruction::IOPQ:
      case Instruction::IADDQ:
         return dreg->get(D_RB);
      case Instruction::IPUSHQ:
      case Instruction::IPOPQ:
      case Instruction::ICALL:
      case Instruction::IRET:
         return RegisterFile::rsp;
      default:
         return RegisterFile::RNONE;
   }
}
/*
* Returns dstM.
*/
uint64_t DecodeStage::getDDstM(PipeReg * dreg)
{
   switch(dreg->get(D_ICODE))
   {
      case Instruction::IMRMOVQ:
      case Instruction::IPOPQ:
         return dreg->get(D_RA);
      default:
         return RegisterFile::RNONE;
   }
}
/*
* Returns valA.
*/
uint64_t DecodeStage::getDvalA(PipeReg * dreg, PipeReg * ereg, PipeReg * mreg, PipeReg * wreg, uint64_t src_A)
{
   uint64_t r_valA = 0;
   bool flag3 = false;
   //I would have gotten away with a switch statement if it wasnt for those pesky static const values :(
   if(src_A == RegisterFile::RNONE)
   {
      return 0;
   }
   else if(src_A == Stage::e_dstE)
   {
      r_valA = Stage::e_valE;
   }
   else if (src_A == mreg->get(M_DSTM))
   {
      r_valA = Stage::m_valM;
   }
   else if(src_A == mreg->get(M_DSTE))
   {
      r_valA = mreg->get(M_VALE);
   }
   else if (src_A == wreg->get(W_DSTM))
   {
      r_valA = wreg->get(W_VALM);
   }
   else if(src_A == wreg->get(W_DSTE))
   {
      r_valA = wreg->get(W_VALE);
   }
   else 
   {
      r_valA = Stage::rf->readRegister(getDSrcA(dreg), flag3);
   }
   return r_valA; 
}
/*
* Returns valB.
*/
uint64_t DecodeStage::getDvalB(PipeReg * dreg, PipeReg * ereg, PipeReg * mreg, PipeReg * wreg, uint64_t src_B)
{
   uint64_t r_valB = 0;
   bool flag4 = false;
   if(src_B == RegisterFile::RNONE)
   {
      return 0;
   }
   else if(src_B == Stage::e_dstE)
   {
      r_valB = Stage::e_valE;
   }
   else if(src_B == mreg->get(M_DSTM))
   {
      r_valB = Stage::m_valM;
   }
   else if(src_B == mreg->get(M_DSTE))
   {
      r_valB = mreg->get(M_VALE);
   }
   else if (src_B == mreg->get(W_DSTM))
   {
      r_valB = wreg->get(W_VALM);
   }
   else if(src_B == wreg->get(W_DSTE))
   {
      r_valB = wreg->get(W_VALE);
   }
   else 
   {
      r_valB = Stage::rf->readRegister(getDSrcB(dreg), flag4);
   }
   return r_valB;   
}

/**
 * Returns wether we need to bubble E.
 */
bool DecodeStage::calculateCC(PipeReg * ereg, uint64_t dsrcA, uint64_t dsrcB)
{
   uint64_t eIcode = ereg->get(E_ICODE);
   uint64_t eDstM = ereg->get(E_DSTM);
   bool ret = false;
   if (eIcode == Instruction::IJXX && !Stage::e_Cnd)
   {
      ret = true;
   }
   else if(eIcode == Instruction::IMRMOVQ || eIcode == Instruction::IPOPQ)
   {
      if(eDstM == dsrcA || eDstM == dsrcB)
      {
         ret = true;
      }
   }
   return ret;
}