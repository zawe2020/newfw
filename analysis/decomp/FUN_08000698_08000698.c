
undefined8 FUN_08000698(int param_1,uint param_2)

{
  int iVar1;
  int iVar2;
  undefined4 local_1c;
  
  local_1c = param_1;
  if (*(ushort *)(param_1 * 2 + DAT_0800072c) != param_2) {
    *(short *)(param_1 * 2 + DAT_0800072c) = (short)param_2;
    iVar2 = DAT_08000734;
    iVar1 = DAT_08000730;
    *(undefined4 *)(DAT_08000730 + 0x18) = 0x200;
    *(undefined4 *)(iVar2 + 0x28) = 0x100;
    FUN_0800060c(1);
    *(undefined4 *)(iVar1 + 0x28) = 0x200;
    FUN_08000644(param_1);
    FUN_0800060c(1);
    *(undefined4 *)(iVar2 + 0x28) = 0x100;
    local_1c = 0x10;
    do {
      if ((short)param_2 < 0) {
        *(undefined4 *)(iVar2 + 0x18) = 0x200;
      }
      else {
        *(undefined4 *)(iVar2 + 0x28) = 0x200;
      }
      FUN_0800060c(1);
      *(undefined4 *)(iVar2 + 0x18) = 0x100;
      FUN_0800060c(1);
      *(undefined4 *)(iVar2 + 0x28) = 0x100;
      FUN_0800060c(1);
      local_1c = local_1c + -1;
      param_2 = (param_2 & 0x7fff) << 1;
    } while (local_1c != 0);
    FUN_0800060c(1);
    *(undefined4 *)(iVar1 + 0x18) = 0x200;
    FUN_0800060c(1);
    *(undefined4 *)(iVar2 + 0x18) = 0x100;
    *(undefined4 *)(iVar2 + 0x18) = 0x200;
    local_1c = 0;
  }
  return CONCAT44(local_1c,param_1);
}


