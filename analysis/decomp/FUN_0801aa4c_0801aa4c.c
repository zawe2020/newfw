
undefined8 FUN_0801aa4c(uint *param_1,uint param_2)

{
  uint *puVar1;
  int iVar2;
  uint *puVar3;
  uint *puVar4;
  uint uVar5;
  uint *puVar6;
  uint uVar7;
  uint *local_20;
  
  uVar5 = (param_2 + 3 & 0xfffffffc) + 8;
  local_20 = param_1;
  if (uVar5 < 0xc) {
    uVar5 = 0xc;
LAB_0801aa60:
    if (uVar5 < param_2) goto LAB_0801aacc;
    FUN_0801ab4c(param_1);
    puVar3 = DAT_0801ab48;
    puVar6 = (uint *)*DAT_0801ab48;
    for (puVar1 = (uint *)*DAT_0801ab48; puVar1 != (uint *)0x0; puVar1 = (uint *)puVar1[1]) {
      uVar7 = *puVar1 - uVar5;
      if (-1 < (int)uVar7) {
        if (uVar7 < 0xc) {
          if (puVar6 == puVar1) {
            *DAT_0801ab48 = puVar1[1];
          }
          else {
            puVar6[1] = puVar1[1];
          }
          goto LAB_0801aafc;
        }
        puVar4 = (uint *)((int)puVar1 + uVar5);
        *puVar1 = uVar5;
        if (puVar6 == puVar1) {
          *puVar3 = (uint)puVar4;
        }
        else {
          puVar6[1] = (uint)puVar4;
        }
        uVar5 = puVar1[1];
        *puVar4 = uVar7;
        goto LAB_0801aaec;
      }
      puVar6 = puVar1;
    }
    puVar1 = (uint *)FUN_0801aa08(param_1,uVar5);
    if (puVar1 != (uint *)0xffffffff) {
      *puVar1 = uVar5;
LAB_0801aafc:
      FUN_0801ab5c(param_1);
      puVar6 = puVar1 + 1;
      puVar3 = (uint *)((int)puVar1 + 0xbU & 0xfffffff8);
      if (puVar3 != puVar6) {
        *(int *)((int)puVar1 + ((int)puVar3 - (int)puVar6)) = (int)puVar6 - (int)puVar3;
      }
      goto LAB_0801aad2;
    }
    puVar1 = (uint *)*puVar3;
    for (local_20 = (uint *)*puVar3; local_20 != (uint *)0x0; local_20 = (uint *)local_20[1]) {
      puVar1 = local_20;
    }
    if (puVar1 != (uint *)0x0) {
      uVar7 = *puVar1;
      iVar2 = FUN_0801ab6c(param_1,0);
      if ((int)puVar1 + uVar7 == iVar2) {
        uVar7 = *puVar1;
        iVar2 = FUN_0801aa08(param_1,uVar5 - uVar7);
        if (iVar2 != -1) {
          *puVar1 = *puVar1 + (uVar5 - uVar7);
          puVar6 = (uint *)*puVar3;
          if (((uint *)*puVar3)[1] == 0) {
            *puVar3 = 0;
          }
          else {
            do {
              puVar4 = puVar6;
              puVar6 = (uint *)puVar4[1];
            } while ((uint *)puVar4[1] != puVar1);
            uVar5 = 0;
LAB_0801aaec:
            puVar4[1] = uVar5;
          }
          goto LAB_0801aafc;
        }
      }
    }
    *param_1 = 0xc;
    FUN_0801ab5c(param_1);
  }
  else {
    if (-1 < (int)uVar5) goto LAB_0801aa60;
LAB_0801aacc:
    *param_1 = 0xc;
  }
  puVar3 = (uint *)0x0;
LAB_0801aad2:
  return CONCAT44(local_20,puVar3);
}


