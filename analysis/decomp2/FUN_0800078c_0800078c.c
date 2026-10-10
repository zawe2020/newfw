
void FUN_0800078c(uint param_1,int param_2)

{
  ushort uVar1;
  
  if (param_2 == 0) {
    uVar1 = (ushort)(-0x41 >> (param_1 & 0xff)) & *DAT_080007b4;
  }
  else {
    uVar1 = *DAT_080007b4 | (ushort)(0x40 >> (param_1 & 0xff));
  }
  *DAT_080007b4 = uVar1;
  FUN_08000698(0x33);
  return;
}


