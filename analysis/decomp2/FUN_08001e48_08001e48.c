
bool FUN_08001e48(int param_1)

{
  ushort uVar1;
  ushort uVar2;
  uint uVar3;
  int iVar4;
  ushort uVar5;
  int iVar6;
  uint uVar7;
  int iVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  ushort *puVar13;
  int iVar14;
  int local_28;
  
  uVar10 = DAT_08002000;
  if (param_1 == 0) {
    uVar11 = 0x80 - *(int *)(DAT_08001ff0 + 4);
    local_28 = DAT_08001ff8;
    puVar13 = DAT_08001ff4;
    iVar8 = DAT_08001ffc;
  }
  else {
    local_28 = DAT_08002008;
    uVar11 = *DAT_08002004;
    puVar13 = DAT_0800200c;
    iVar8 = DAT_08002010;
  }
  uVar12 = uVar11 & 0xffff;
  uVar3 = 0x80;
  do {
    if (*puVar13 == uVar12) {
      return false;
    }
    uVar7 = 0x80;
    while( true ) {
      uVar1 = *puVar13;
      uVar9 = (uint)uVar1;
      uVar2 = (ushort)uVar11;
      if (uVar9 == uVar12) {
        if (uVar7 != 0) {
          return false;
        }
        goto LAB_08001fac;
      }
      if (*(char *)(iVar8 + uVar9) == -0x55) break;
      uVar7 = uVar7 - 1 & 0xffff;
      if (uVar7 == uVar10) goto LAB_08001ea6;
      *puVar13 = uVar1 + 1 & 0x7f;
    }
    if (uVar7 == 0) goto LAB_08001fac;
LAB_08001ea6:
    uVar5 = uVar2 - uVar1;
    if (uVar12 <= uVar9) {
      uVar5 = (uVar2 + 0x80) - uVar1;
    }
    if (uVar5 < 8) {
      return false;
    }
    uVar7 = uVar9 + 1 & 0x7f;
    if (*(char *)(iVar8 + uVar7) == -0x33) {
      if (uVar3 == 0) goto LAB_08001fac;
      goto LAB_08001ecc;
    }
    uVar3 = uVar3 - 1 & 0xffff;
    *puVar13 = (ushort)uVar7;
    if (uVar3 == uVar10) {
LAB_08001ecc:
      uVar10 = (uint)*puVar13;
      uVar11 = uVar10 + 2 & 0x7f;
      uVar1 = CONCAT11(*(undefined1 *)(iVar8 + (uVar11 + 1 & 0x7f)),*(undefined1 *)(iVar8 + uVar11))
      ;
      uVar3 = (uint)uVar1;
      iVar14 = (int)(short)uVar1;
      if (uVar3 + 8 < 0x81) {
        if ((int)(uint)uVar5 <= iVar14 + 7) {
          return false;
        }
        uVar11 = uVar11 + 2 & 0x7f;
        uVar12 = iVar14 + 2 + uVar11 & 0x7f;
        if ((*(char *)(iVar8 + uVar12) == -0x24) &&
           (*(char *)(iVar8 + (uVar12 + 1 & 0x7f)) == -0x46)) {
          iVar6 = iVar8 + uVar11;
          if (uVar12 < uVar11) {
            uVar11 = 0x80 - uVar11 & 0xffff;
            FUN_0801acb8(local_28,iVar6,uVar11);
            iVar4 = local_28 + uVar11;
            iVar6 = iVar8;
            uVar11 = uVar12;
          }
          else {
            uVar11 = uVar12 - uVar11;
            iVar4 = local_28;
          }
          FUN_0801acb8(iVar4,iVar6,uVar11);
          uVar11 = uVar12 + 2 & 0x7f;
          iVar6 = iVar8 + uVar10;
          if (uVar11 < uVar10) {
            FUN_0801a9f4(iVar6,0,0x80 - uVar10);
            iVar6 = iVar8;
            uVar10 = uVar11;
          }
          else {
            uVar10 = uVar11 - uVar10;
          }
          FUN_0801a9f4(iVar6,0,uVar10);
          *puVar13 = (ushort)uVar11;
          iVar8 = DAT_08002014;
          uVar10 = 0;
          do {
            *(byte *)(local_28 + uVar10) =
                 *(byte *)(iVar8 + (uVar10 & 0xf)) ^ *(byte *)(local_28 + uVar10);
            uVar10 = uVar10 + 1;
          } while (uVar10 < uVar3 + 2);
          uVar10 = 0;
          for (uVar11 = 0; (uVar11 & 0xffff) < uVar3; uVar11 = uVar11 + 1) {
            iVar8 = 8;
            uVar10 = uVar10 ^ (uint)*(byte *)(local_28 + uVar11) << 8;
            do {
              if ((short)uVar10 < 0) {
                uVar10 = (int)(short)uVar10 << 1 ^ DAT_08002018;
              }
              else {
                uVar10 = uVar10 << 1;
              }
              uVar10 = uVar10 & 0xffff;
              iVar8 = iVar8 + -1;
            } while (iVar8 != 0);
          }
          return CONCAT11(*(undefined1 *)(local_28 + iVar14 + 1),*(undefined1 *)(local_28 + iVar14))
                 == uVar10;
        }
      }
LAB_08001fac:
      *puVar13 = uVar2;
      return false;
    }
  } while( true );
}


