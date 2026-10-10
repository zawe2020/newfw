
/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Function: __gnu_thumb1_case_uqi replaced with injection: switch8_r0 */
/* WARNING (jumptable): Removing unreachable block (ram,0x0801587c) */
/* WARNING: Removing unreachable block (ram,0x0801587c) */

undefined8 FUN_08015224(uint param_1,int param_2,int param_3)

{
  byte bVar1;
  short sVar2;
  char *pcVar3;
  undefined2 *puVar4;
  uint *puVar5;
  undefined1 *puVar6;
  undefined1 uVar7;
  int iVar8;
  undefined4 uVar9;
  char cVar10;
  char *pcVar11;
  char *pcVar12;
  uint uVar13;
  byte *pbVar14;
  int iVar15;
  bool bVar16;
  undefined8 uVar17;
  char *pcVar18;
  short *psVar19;
  int iVar20;
  
  iVar15 = DAT_080154f0;
  if (((param_1 == 0xd) && (*DAT_080154f4 == '\0')) && (*(char *)(DAT_080154f0 + 0x26) != '\0')) {
    FUN_0800397c();
    *DAT_080154f8 = 0;
    return CONCAT44(param_2,param_3);
  }
  iVar8 = param_2;
  iVar20 = param_3;
  if (*DAT_080154fc == '\x05') {
    FUN_0800f7d0(0);
  }
  *DAT_08015500 = 1000;
  if (((param_2 != 0) && (*(char *)(iVar15 + 0x1d) != '\0')) && (param_1 != 0x10)) {
    *DAT_08015504 = 200;
  }
  if (*(char *)(iVar15 + 0x3c) != '\0') {
    *DAT_08015508 = *(char *)(iVar15 + 0x3c) * '\x1e';
  }
  pcVar12 = DAT_0801550c;
  if (param_2 == 0) {
    if (*DAT_0801550c != '\0') {
      FUN_0800146c();
      *pcVar12 = '\0';
    }
    pcVar12 = DAT_08015510;
    if (*DAT_08015510 != '\0') {
      FUN_08007020();
      *pcVar12 = '\0';
    }
    if (*DAT_08015514 != '\0') {
      *DAT_08015514 = '\0';
    }
    pcVar12 = DAT_08015518;
    if (*DAT_08015518 != '\0') {
      FUN_0800c494(*(undefined2 *)(*DAT_0801551c + 0x1e),*(undefined1 *)(iVar15 + 0xd),*DAT_0801551c
                   ,1,param_3,iVar8,iVar20);
      *pcVar12 = '\0';
      iVar8 = FUN_08000ed0();
      if ((iVar8 == 0) && (*DAT_08015520 == '\0')) {
        *DAT_08015520 = '\x01';
      }
    }
  }
  else {
    iVar8 = FUN_08001b3c();
    pcVar12 = DAT_08015534;
    if ((param_1 != 0x10) || ((int)((uint)*DAT_08015538 << 0x1f) < 0)) {
      if ((*DAT_08015534 != '\x01') || ((iVar8 != 10 && (1 < iVar8 - 0xcU)))) {
        FUN_0800397c();
      }
      if ((param_1 == 0xd) && (param_3 != 0)) {
        FUN_080103ec();
        *DAT_080154f8 = 1;
        if (*DAT_0801553c != '\0') {
          FUN_080102a0();
        }
        *DAT_08015540 = 0;
      }
    }
    if (*pcVar12 == '\x01') {
      *DAT_08015544 = 0x28;
    }
  }
  pcVar12 = DAT_08015548;
  iVar8 = *DAT_08015524;
  if (*(char *)(iVar8 + 0x32) == '\x03') {
LAB_08015444:
    bVar16 = false;
    if ((*DAT_08015564 != '\0') && (*DAT_08015568 == '\0')) {
      bVar16 = *DAT_08015534 == '\0';
    }
    bVar1 = *DAT_08015528;
    pcVar12 = DAT_080157e4;
    if (bVar1 == 0) {
      if ((*(char *)(iVar15 + 0x19) == '\0' && !bVar16) || (*DAT_080154fc == '\x01'))
      goto LAB_08015476;
      if (param_1 != 0x10) goto LAB_080154ac;
    }
    else {
      if ((*(char *)(iVar15 + 0x19) == '\0' && !bVar16) || (*DAT_080154fc == '\x01')) {
LAB_08015476:
        if ((9 < param_1) && (param_1 != 0xf)) {
          if (param_1 != 0x10) goto LAB_08015714;
          goto LAB_0801559c;
        }
LAB_08015480:
        if (*DAT_0801556c != '\0') {
          if (param_2 == 0) {
            uVar17 = FUN_0801524a();
            return uVar17;
          }
          if (param_3 != 0) {
            uVar17 = FUN_0801524a();
            return uVar17;
          }
          uVar9 = 2;
LAB_080154c6:
          FUN_0800d5bc(uVar9);
          uVar17 = FUN_0801524a();
          return uVar17;
        }
      }
      else {
LAB_080154ac:
        if (param_1 == 0xd) {
          if (param_2 == 0) {
            uVar17 = FUN_0801524a();
            return uVar17;
          }
          if (bVar16) {
            uVar9 = 1;
            *DAT_08015568 = '\x01';
            *DAT_08015530 = '\x01';
            goto LAB_080154c6;
          }
          if (bVar1 < 2) {
            if (param_3 != 0) {
              FUN_0801524a();
                    /* WARNING: Bad instruction - Truncating control flow here */
              halt_baddata();
            }
          }
          else {
LAB_08015584:
            if (param_3 != 0) {
              uVar17 = FUN_0801524a();
              return uVar17;
            }
            if (param_1 == 10) {
              uVar17 = FUN_0801524a();
              return uVar17;
            }
          }
LAB_080154dc:
          FUN_0800d5bc(2);
          *DAT_0801552c = 4;
          goto LAB_080154e8;
        }
        if (param_1 == 0xf) {
          if (param_2 == 0) {
            uVar17 = FUN_0801524a();
            return uVar17;
          }
          if (param_3 == 0) goto LAB_080154dc;
          goto LAB_08015480;
        }
        if ((1 < bVar1) || (1 < param_1 - 0x11)) {
          if (param_2 != 0) goto LAB_08015584;
          if (param_1 != 10) {
            FUN_0801524a();
          }
          goto LAB_080154dc;
        }
      }
LAB_08015714:
      pcVar12 = DAT_08015840;
    }
LAB_0801559c:
    iVar15 = 0;
    if ((*pcVar12 != '\0') && (iVar15 = param_3, param_2 == 0)) {
      iVar15 = 1;
      *pcVar12 = '\0';
    }
    pcVar12 = DAT_080157e8;
    if ((*DAT_080157e8 != '\0') && ((param_1 == 0x10 || (param_1 == 0xd)))) {
      FUN_080005f4();
    }
    if (iVar15 == 0) {
      if (*DAT_080157ec == '\x01') {
        if (param_1 == 0x10) {
          FUN_080150c0(param_2);
        }
        else if ((param_1 == 0x11) && (*(char *)(iVar8 + 0x32) != '\x03')) {
          if (param_2 == 0) {
            FUN_08000698(0x70,0);
            uVar9 = 0;
          }
          else {
            FUN_08000698(0x70,0xe000);
            uVar9 = DAT_08015844;
          }
          FUN_08000698(0x71,uVar9);
        }
      }
      else {
        bVar1 = *DAT_0801581c;
        if (bVar1 == 0xff) {
LAB_08015764:
          iVar15 = FUN_08000ed0();
          if (iVar15 == 0) {
            FUN_08000b78(param_1,param_2,param_3);
          }
          else if ((param_3 == 0) && (param_2 != 0)) {
            cVar10 = '\x02';
            pcVar12 = DAT_080157f0;
            goto LAB_08015342;
          }
        }
        else {
          if (param_1 - 0x11 < 2) {
            if (*pcVar12 == '\0') goto LAB_08015764;
          }
          else if ((((param_1 == 0xd) && (param_3 == 0)) && (param_2 != 0)) &&
                  (iVar15 = FUN_08000ed0(), iVar15 != 0)) {
            FUN_08005328();
            cVar10 = (char)param_3;
            pcVar12 = DAT_08015834;
            goto LAB_08015342;
          }
          (**(code **)((uint)bVar1 * 4 + DAT_08015848))(param_1,param_2,param_3);
        }
      }
    }
  }
  else {
    if (param_1 == 0x12) {
      if (*(char *)(iVar15 + 0x40) != '\x10') {
        pcVar11 = (char *)(iVar15 + 0x41);
LAB_08015306:
        if (*pcVar11 != '\x10') goto LAB_08015444;
      }
    }
    else {
      if (param_1 != 0x11) goto LAB_08015444;
      if (*(char *)(iVar15 + 0x42) != '\x10') {
        pcVar11 = (char *)(iVar15 + 0x43);
        goto LAB_08015306;
      }
    }
    if (((*(char *)(iVar15 + 0x19) == '\0') || (*DAT_08015528 == 0)) || (*DAT_080154fc == '\x01')) {
      if (param_2 == 0) {
        if (*DAT_08015548 != '\0') {
          FUN_080150c0(0);
          *(char *)(iVar15 + 0xd) = *DAT_08015550;
          *(undefined1 *)(iVar15 + 0x23) = *DAT_08015554;
          *(undefined1 *)(iVar15 + 0x24) = *DAT_08015558;
          *DAT_08015560 = 0;
          FUN_080012f4();
          FUN_0800fe1c(1);
          *pcVar12 = '\0';
        }
      }
      else if (((*DAT_08015548 == '\0') && (*DAT_080154fc != '\x01')) && (*DAT_0801554c == '\0')) {
        cVar10 = *(char *)(iVar15 + 0xd);
        *DAT_08015550 = cVar10;
        *DAT_08015554 = *(undefined1 *)(iVar15 + 0x23);
        *DAT_08015558 = *(undefined1 *)(iVar15 + 0x24);
        *(bool *)(iVar15 + 0xd) = cVar10 == '\0';
        *(char *)(iVar15 + 0x23) = (cVar10 == '\0') + '\x01';
        *(undefined1 *)(iVar15 + 0x24) = 1;
        FUN_080012f4();
        FUN_0800fe1c(1);
        *pcVar12 = '\x01';
        FUN_080150c0(1);
      }
      cVar10 = '\x01';
      *DAT_0801555c = 1;
      pcVar12 = DAT_08015530;
    }
    else {
      if ((param_2 == 0) || (param_3 != 0)) goto LAB_080155dc;
      FUN_0800d5bc(2);
      *DAT_0801552c = 4;
      cVar10 = '\x01';
      pcVar12 = DAT_08015530;
    }
LAB_08015342:
    *pcVar12 = cVar10;
  }
LAB_080155dc:
  pcVar12 = DAT_080157f0;
  if (*DAT_080157f0 != '\0') {
    FUN_0800d5bc();
    *pcVar12 = '\0';
  }
  pcVar11 = DAT_080157f8;
  pcVar12 = DAT_080157f4;
  if (*DAT_080157f4 != '\0') {
    *DAT_080157fc = 0x28;
    FUN_0800c73c();
    *pcVar11 = '\x01';
    *pcVar12 = '\0';
  }
  pcVar12 = DAT_08015800;
  if (*DAT_08015800 != '\0') {
    if (param_3 == 0) {
      FUN_08007020();
    }
    else {
      *DAT_0801584c = 1;
    }
    *pcVar12 = '\0';
    *DAT_08015804 = 1;
  }
  if ((*DAT_08015808 != '\0') && (*DAT_08015808 = '\0', param_3 != 0)) {
    *DAT_0801580c = 1;
  }
  if (*DAT_08015810 != '\0') {
    *DAT_08015810 = '\0';
    if (param_3 == 0) {
      FUN_0800146c();
    }
    else {
      *DAT_08015850 = 1;
    }
  }
  pcVar12 = DAT_08015818;
  sVar2 = *DAT_08015814;
  if (sVar2 != 0) {
    psVar19 = DAT_08015814;
    if ((param_3 == 0) && (param_2 == 0)) {
LAB_08015682:
      FUN_0800c494(*(undefined2 *)(*DAT_08015820 + 0x1e),*(undefined1 *)(DAT_08015824 + 0xd),
                   *DAT_08015820,(char)sVar2);
      iVar15 = FUN_08000ed0();
      if ((iVar15 == 0) && (*pcVar12 == '\0')) {
        *pcVar12 = '\x01';
      }
    }
    else {
      iVar15 = FUN_08001b3c();
      if (((iVar15 != 0) && (*DAT_0801581c == 1)) || (*DAT_0801581c == 2)) goto LAB_08015682;
      *DAT_08015854 = 1;
      if (*DAT_08015834 == -1) {
        *DAT_08015834 = '\0';
      }
    }
    *psVar19 = 0;
  }
  pcVar3 = DAT_08015828;
  cVar10 = *pcVar12;
  if (cVar10 == '\0') {
    if (*DAT_08015828 != '\0') goto LAB_080156ee;
  }
  else {
    uVar7 = *(undefined1 *)(DAT_08015824 + 0xd);
    *DAT_0801582c = uVar7;
    pcVar18 = DAT_08015830;
    if (*DAT_08015830 != '\0') {
      FUN_08006590(0,cVar10);
      uVar7 = 1;
    }
    FUN_08006590(uVar7,cVar10);
    if (*DAT_08015834 == -1) {
      *DAT_08015834 = '\0';
    }
    *pcVar3 = '\x01';
    *pcVar12 = '\0';
    *pcVar18 = '\0';
LAB_080156ee:
    FUN_080012f4();
    FUN_0800fe1c(1);
    *pcVar3 = '\0';
    if (*DAT_08015838 != '\0') {
      FUN_0800060c(DAT_0801583c);
      FUN_0800f974(2);
    }
  }
  puVar4 = puRam08015a4c;
  if (*pcVar11 == '\0') goto switchD_0801587c_caseD_2;
  *pcVar11 = '\0';
  *puVar4 = 0x28;
  iVar8 = FUN_08001b3c();
  iVar15 = DAT_08015ac4;
  puVar5 = puRam08015a54;
  switch(iVar8) {
  case 1:
    uVar13 = (uint)*(byte *)(iRam08015a50 + 0x18);
    goto LAB_08015902;
  default:
    goto switchD_0801587c_caseD_2;
  case 3:
    pbVar14 = (byte *)(*piRam08015a60 + 0x2b);
    goto LAB_080158f8;
  case 7:
    uVar13 = (uint)(*(char *)(iRam08015a80 + 0x1f) == '\x03');
    goto LAB_080158ca;
  case 8:
    iVar15 = iRam08015a64;
    goto LAB_08015900;
  case 9:
    uVar13 = 0;
    if (*(char *)(iRam08015a50 + 0x1d) != '\0') {
      uVar13 = (uint)*(byte *)(iRam08015a50 + 0x1e);
    }
    goto LAB_080158ca;
  case 10:
    pbVar14 = pbRam08015a6c;
    iVar15 = iRam08015a70;
    if (*pcRam08015a68 != '\0') break;
    goto LAB_08015900;
  case 0xb:
    pbVar14 = pbRam08015a74;
    break;
  case 0xc:
    iVar15 = 0x90;
    goto LAB_08015920;
  case 0xd:
    iVar15 = 0x121;
    goto LAB_0801592c;
  case 0xe:
    cVar10 = *(char *)(iRam08015a7c + 0x1f);
    goto LAB_08015942;
  case 0xf:
    iVar15 = iRam08015a50;
    goto LAB_08015900;
  case 0x10:
    pbVar14 = pbRam08015a84;
    break;
  case 0x14:
    iVar15 = iRam08015a88;
    goto LAB_08015900;
  case 0x15:
    pbVar14 = pbRam08015a8c;
    break;
  case 0x16:
    pbVar14 = pbRam08015a90;
    break;
  case 0x19:
    pbVar14 = pbRam08015a94;
    break;
  case 0x1a:
    iVar15 = iRam08015a98;
LAB_08015900:
    uVar13 = (uint)*(byte *)(iVar15 + 0x1f);
    goto LAB_08015902;
  case 0x1e:
    pbVar14 = (byte *)(*piRam08015a60 + 0x30);
LAB_080158f8:
    uVar13 = (uint)*pbVar14;
    goto LAB_080158ca;
  case 0x1f:
    pbVar14 = pbRam08015a9c;
    break;
  case 0x20:
    cVar10 = *pcRam08015aac;
LAB_08015942:
    uVar13 = (uint)(cVar10 != '\0');
    goto LAB_080158ca;
  case 0x21:
    pbVar14 = pbRam08015ab0;
    break;
  case 0x23:
    pbVar14 = pbRam08015aa0;
    break;
  case 0x24:
    pbVar14 = pbRam08015aa4;
    if ((*(char *)(*piRam08015a60 + 0x32) == '\x01') ||
       (pbVar14 = pbRam08015aa8, *(char *)(*piRam08015a60 + 0x32) != '\x04')) break;
    uVar13 = 0;
    goto LAB_08015902;
  case 0x26:
    *puRam08015a54 = 0;
    goto switchD_0801587c_caseD_2;
  case 0x27:
    pbVar14 = pbRam08015ab4;
    break;
  case 0x28:
    uVar13 = (uint)*psRam08015ab8;
    goto LAB_08015902;
  case 0x2b:
    pbVar14 = DAT_08015ac8;
    break;
  case 0x2c:
    pbVar14 = DAT_08015acc;
    break;
  case 0x2f:
    pbVar14 = DAT_08015ad0;
    break;
  case 0x30:
    pbVar14 = pbRam08015a78;
    break;
  case 0x31:
    pbVar14 = DAT_08015ad4;
    break;
  case 0x32:
    pbVar14 = DAT_08015ad8;
    break;
  case 0x34:
    uVar13 = (uint)*(ushort *)(iRam08015abc + 6);
    goto LAB_08015902;
  case 0x35:
  case 0x36:
  case 0x37:
  case 0x38:
  case 0x39:
  case 0x3a:
    cVar10 = **(char **)((iVar8 + -0x35) * 4 + DAT_08015ac0);
    uVar13 = 0;
    *puRam08015a54 = 0;
    do {
      if (*(char *)(iVar15 + 4) == cVar10) {
        *puVar5 = uVar13;
        break;
      }
      uVar13 = uVar13 + 1;
      iVar15 = iVar15 + 8;
    } while (uVar13 != 0x10);
    goto switchD_0801587c_caseD_2;
  case 0x3b:
    iVar15 = 0x91;
LAB_08015920:
    iVar15 = iVar15 << 1;
LAB_0801592c:
    uVar13 = (uint)*(byte *)(iRam08015a50 + iVar15);
LAB_080158ca:
    *puRam08015a54 = uVar13;
    goto switchD_0801587c_caseD_2;
  }
  uVar13 = (uint)*pbVar14;
LAB_08015902:
  *puRam08015a54 = uVar13;
switchD_0801587c_caseD_2:
  pcVar12 = pcRam08015a58;
  if (*pcRam08015a58 != '\0') {
    FUN_0800fc4c();
    *pcVar12 = '\0';
  }
  puVar6 = puRam08015a5c;
  FUN_08001b80(*puRam08015a5c);
  *puVar6 = 0xff;
LAB_080154e8:
  *DAT_08015530 = '\x01';
  uVar17 = FUN_0801524a();
  return uVar17;
}


