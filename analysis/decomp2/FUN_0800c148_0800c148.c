
void FUN_0800c148(int param_1)

{
  int *piVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  ushort *puVar5;
  undefined1 *puVar6;
  uint uVar7;
  ushort *puVar8;
  ushort *local_b0;
  uint local_ac;
  undefined1 local_a7;
  ushort local_a6;
  uint local_a4;
  undefined4 local_a0;
  ushort local_9c;
  byte local_9a;
  undefined1 uStack_99;
  undefined1 auStack_98 [12];
  char local_8c;
  undefined1 local_8b;
  undefined4 local_88;
  undefined4 local_84;
  undefined4 local_80;
  undefined4 local_7c;
  
  puVar8 = DAT_0800c2f8;
  if (param_1 == 0) {
    puVar8 = DAT_0800c2fc;
  }
  uVar3 = (uint)*puVar8;
  if (uVar3 == DAT_0800c300) {
    piVar1 = DAT_0800c324;
    if (param_1 == 0) {
      piVar1 = DAT_0800c310;
    }
    if (*(int *)(puVar8 + 4) != *piVar1) {
      return;
    }
    *DAT_0800c314 = 0xc;
    FUN_0801a9f4(&uStack_99,0,0x81);
    local_9a = (byte)puVar8[3];
    uVar3 = (uint)local_9a;
    local_a0 = CONCAT22(local_9a + 4,(short)DAT_0800c328);
    local_9c = puVar8[2];
    uVar7 = (uint)local_9c;
    if (*DAT_0800c320 == '\0') {
      puVar6 = auStack_98;
      for (; uVar3 != 0; uVar3 = uVar3 - uVar4 & 0xff) {
        FUN_08001da4(uVar7,uVar3,&local_a4,&local_a6,0);
        if (local_a4 < 0x1000000) {
          FUN_080046b8(local_a4,puVar6,local_a6);
        }
        else {
          FUN_0801a9f4(puVar6,0xff);
        }
        uVar4 = (uint)local_a6;
        uVar7 = uVar7 + uVar4 & 0xffff;
        puVar6 = puVar6 + uVar4;
      }
    }
    iVar2 = (byte)puVar8[3] + 8;
  }
  else {
    if (uVar3 < DAT_0800c300) {
      if (uVar3 != DAT_0800c304) {
        return;
      }
    }
    else {
      if (uVar3 == DAT_0800c308) {
        piVar1 = DAT_0800c324;
        if (param_1 == 0) {
          piVar1 = DAT_0800c310;
        }
        if (*(int *)(puVar8 + 4) != *piVar1) {
          return;
        }
        *DAT_0800c314 = 0xc;
        local_a0 = DAT_0800c32c;
        local_9c = puVar8[2];
        if (*DAT_0800c320 == '\0') {
          puVar5 = puVar8 + 6;
          for (uVar3 = 0; uVar3 < (byte)((byte)puVar8[3] >> 3); uVar3 = uVar3 + 1) {
            uVar7 = 8;
            local_ac = (uint)puVar8[2] + uVar3 * 8;
            local_b0 = puVar5;
            do {
              local_ac = local_ac & 0xffff;
              FUN_08001da4(local_ac,uVar7,&local_a4,&local_a6,&local_a7);
              if (local_a4 < 0x1000000) {
                FUN_08006c0c(local_a4,local_b0,local_a6,local_a7);
              }
              uVar4 = (uint)local_a6;
              local_ac = uVar4 + local_ac;
              uVar7 = uVar7 - uVar4 & 0xffff;
              local_b0 = (ushort *)((int)local_b0 + uVar4);
            } while (uVar7 != 0);
            puVar5 = puVar5 + 4;
          }
        }
        iVar2 = 6;
        goto LAB_0800c1bc;
      }
      if (uVar3 != DAT_0800c30c) {
        return;
      }
      FUN_08000bf0();
    }
    piVar1 = DAT_0800c324;
    if (param_1 == 0) {
      piVar1 = DAT_0800c310;
    }
    *piVar1 = *(int *)(puVar8 + 2);
    *DAT_0800c314 = 0xc;
    FUN_080005b0();
    local_a0 = DAT_0800c318;
    FUN_0801ac7e(&local_9c,DAT_0800c31c);
    local_8c = *DAT_0800c320;
    local_8b = 0;
    iVar2 = 0x28;
    local_88 = 0;
    local_84 = 0;
    local_80 = 0;
    local_7c = 0;
  }
LAB_0800c1bc:
  FUN_08003424(param_1,&local_a0,iVar2);
  return;
}


