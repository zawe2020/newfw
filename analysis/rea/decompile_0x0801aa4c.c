
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 FUN_0801aa4c(uint *param_1,uint param_2)

{
  uint *puVar1;
  int iVar2;
  uint *puVar3;
  uint *puVar4;
  uint uVar5;
  uint uVar6;
  uint *puVar7;
  uint *local_20;
  
  uVar5 = (param_2 + 3 & 0xfffffffc) + 8;
  local_20 = param_1;
  if (uVar5 < 0xc) {
    uVar5 = 0xc;
LAB_0801aa60:
    if (uVar5 < param_2) goto LAB_0801aacc;
    FUN_0801ab4c(param_1);
    puVar3 = _DAT_200017a4;
    for (puVar1 = _DAT_200017a4; puVar1 != (uint *)0x0; puVar1 = (uint *)puVar1[1]) {
      uVar6 = *puVar1 - uVar5;
      if (-1 < (int)uVar6) {
        if (uVar6 < 0xc) {
          puVar7 = (uint *)puVar1[1];
          if (puVar3 != puVar1) {
            puVar3[1] = puVar1[1];
            puVar7 = _DAT_200017a4;
          }
          goto LAB_0801aafc;
        }
        puVar4 = (uint *)((int)puVar1 + uVar5);
        *puVar1 = uVar5;
        puVar7 = puVar4;
        if (puVar3 != puVar1) {
          puVar3[1] = (uint)puVar4;
          puVar7 = _DAT_200017a4;
        }
        _DAT_200017a4 = puVar7;
        uVar5 = puVar1[1];
        *puVar4 = uVar6;
        goto LAB_0801aaec;
      }
      puVar3 = puVar1;
    }
    puVar1 = (uint *)FUN_0801aa08(param_1,uVar5);
    if (puVar1 != (uint *)0xffffffff) {
      *puVar1 = uVar5;
      puVar7 = _DAT_200017a4;
LAB_0801aafc:
      _DAT_200017a4 = puVar7;
      FUN_0801ab5c(param_1);
      puVar7 = puVar1 + 1;
      puVar3 = (uint *)((int)puVar1 + 0xbU & 0xfffffff8);
      if (puVar3 != puVar7) {
        *(int *)((int)puVar1 + ((int)puVar3 - (int)puVar7)) = (int)puVar7 - (int)puVar3;
      }
      goto LAB_0801aad2;
    }
    puVar1 = _DAT_200017a4;
    for (local_20 = _DAT_200017a4; local_20 != (uint *)0x0; local_20 = (uint *)local_20[1]) {
      puVar1 = local_20;
    }
    if ((puVar1 != (uint *)0x0) &&
       (uVar6 = *puVar1, iVar2 = FUN_0801ab6c(param_1,0), (int)puVar1 + uVar6 == iVar2)) {
      uVar6 = *puVar1;
      iVar2 = FUN_0801aa08(param_1,uVar5 - uVar6);
      if (iVar2 != -1) {
        *puVar1 = *puVar1 + (uVar5 - uVar6);
        puVar3 = _DAT_200017a4;
        if (_DAT_200017a4[1] == 0) {
          _DAT_200017a4 = local_20;
          puVar7 = _DAT_200017a4;
        }
        else {
          do {
            puVar4 = puVar3;
            puVar3 = (uint *)puVar4[1];
          } while ((uint *)puVar4[1] != puVar1);
          uVar5 = 0;
LAB_0801aaec:
          puVar4[1] = uVar5;
          puVar7 = _DAT_200017a4;
        }
        goto LAB_0801aafc;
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

