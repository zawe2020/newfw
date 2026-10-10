
/* WARNING: Function: __gnu_thumb1_case_sqi replaced with injection: switchS8_r0 */
/* WARNING (jumptable): Removing unreachable block (ram,0x0801a126) */
/* WARNING: Removing unreachable block (ram,0x0801a126) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_08018e5a(void)

{
  char cVar1;
  char *pcVar2;
  uint *puVar3;
  short *psVar4;
  int *piVar5;
  char *pcVar6;
  undefined1 *puVar7;
  byte *pbVar8;
  char *pcVar9;
  byte *pbVar10;
  short sVar11;
  ushort uVar12;
  int iVar13;
  ushort *puVar14;
  int iVar15;
  short extraout_r1;
  byte bVar16;
  uint uVar17;
  ushort *extraout_r2;
  char cVar18;
  ushort uVar19;
  short sVar20;
  uint uVar21;
  char *pcVar22;
  char *extraout_r3;
  char *extraout_r3_00;
  char *pcVar23;
  undefined4 uVar24;
  undefined4 extraout_r3_01;
  uint *unaff_r5;
  ushort *puVar25;
  uint uVar26;
  char *unaff_r6;
  undefined2 *unaff_r7;
  bool bVar27;
  undefined2 *in_stack_0000000c;
  undefined2 in_stack_00000028;
  undefined4 in_stack_00000038;
  
  do {
    *DAT_08018fb8 = DAT_08018fc4;
    iVar13 = FUN_08001e48(1);
    if (iVar13 != 0) {
      FUN_0800c148(1);
    }
    puVar3 = DAT_08018fdc;
    pcVar2 = DAT_08018fd0;
    pcVar23 = DAT_08018fcc;
    if (*DAT_08018fcc == '\x01') {
      if ((*DAT_08018fd0 != '\0') || (*DAT_08018fd4 != '\0')) {
        unaff_r6 = (char *)(uint)*DAT_08018fd8;
        uVar26 = *DAT_08018fdc;
        if ((char *)0x1 < unaff_r6) {
          if (*(char *)(DAT_08018fe0 + 0x1f) == '\0') {
            if ((uVar26 == 0) || (uVar26 == 0xfa)) {
              *(uint *)(DAT_08018fe8 + 0x14) = *(uint *)(DAT_08018fe8 + 0x14) ^ 0x2000;
            }
          }
          else {
            if (uVar26 == 0) {
              iVar13 = 0x121;
            }
            else {
              if (uVar26 != DAT_08018ff4) goto LAB_08018eba;
              iVar13 = 0x120;
            }
            FUN_0800055c(*(undefined1 *)(DAT_08018fe4 + iVar13));
          }
        }
LAB_08018eba:
        uVar26 = uVar26 + 1;
        *puVar3 = uVar26;
        unaff_r5 = puVar3;
        if (unaff_r6 == (char *)0x3) {
          uVar17 = DAT_08018ff8;
          if (*(char *)(DAT_08018fe0 + 0x1f) != '\0') {
            uVar17 = DAT_08018fec;
          }
          if (uVar17 < uVar26) {
            *puVar3 = 0;
            goto LAB_08018ed8;
          }
        }
        else if ((DAT_0801913c < uVar26) && (*puVar3 = 0, unaff_r6 == (char *)0x1)) {
LAB_08018ed8:
          FUN_0800415c();
          psVar4 = DAT_08018ff0;
          FUN_0800d198(*DAT_08018ff0,0x1e,1);
          *psVar4 = *psVar4 + 100;
        }
      }
      if ((*DAT_08019140 != '\0') || (*DAT_08019144 != '\0')) {
        *DAT_08019140 = '\0';
        if ((*DAT_08019148 != 0) || (*(char *)(DAT_0801914c + 0x26) == '=')) {
          FUN_0800055c(*(undefined1 *)(DAT_0801914c + 0x121));
        }
        *pcVar2 = '\0';
        *DAT_08019150 = 800;
        FUN_08015048();
        FUN_0800d5bc(8);
        FUN_080013b4(4);
        FUN_08001b58();
      }
    }
    pcVar2 = DAT_08019154;
    if (*DAT_08019154 == '\0') {
      if (*pcVar23 != '\x01') {
        FUN_08000c20();
      }
      iVar15 = FUN_08000ed0();
      pcVar22 = DAT_08019158;
      iVar13 = DAT_0801914c;
      if (iVar15 == 0) {
        unaff_r6 = pcVar22;
        if (((*DAT_08019158 != '\0') && (*DAT_0801917c != '\0')) && (*DAT_0801915c == '\0')) {
          FUN_08010cc0();
          iVar15 = FUN_08000ed0();
          if (iVar15 != 0) goto LAB_08019092;
        }
        pcVar6 = DAT_080194a4;
        if (((((*(char *)(iVar13 + 0x23) == '\0') || (*DAT_080194a4 == '\0')) ||
             ((*pcVar22 != '\0' || ((*DAT_080194a8 != '\0' || (*DAT_080194ac != '\0')))))) ||
            (*pcVar23 == '\x05')) ||
           ((*(char *)(iVar13 + 0xb2) == '\x04' || (*(char *)(iVar13 + 0xfa) == '\x04'))))
        goto LAB_08019092;
        FUN_08010464();
        unaff_r6 = DAT_080194b0;
        if ((*DAT_080194b0 != '\0') && (*DAT_080194b4 == '\0')) {
          FUN_08001b80(0);
        }
        puVar7 = DAT_080194b8;
        *unaff_r6 = '\0';
        *puVar7 = 0;
        puVar7 = DAT_080194bc;
        *pcVar6 = '\0';
        *puVar7 = 0;
      }
      else {
LAB_08019092:
        iVar15 = FUN_08001378();
        piVar5 = DAT_08019870;
        if ((iVar15 == 0) || ((*DAT_0801915c != '\0' || (*DAT_08019160 != '\0')))) {
          if ((*(char *)(iVar13 + 0x23) != '\0') && (*DAT_0801986c == '\0')) {
            bVar16 = *(byte *)(iVar13 + 0xd);
            if (((uint)*(byte *)(iVar13 + 0xc) != (uint)bVar16) &&
               ((*(char *)(iVar13 + 0xb2) == '\x04' || (*(char *)(iVar13 + 0xfa) == '\x04')))) {
              *(byte *)(in_stack_0000000c + 6) = bVar16;
              *piVar5 = (int)(in_stack_0000000c + (uint)bVar16 * 0x24 + 0x40);
              FUN_0800fe1c(0);
              goto LAB_08019112;
            }
          }
        }
        else {
          FUN_0800d7e8();
          pcVar22 = DAT_08019168;
          if ((((*DAT_08019164 != '\x06') && (*DAT_08019168 != '\0')) &&
              (iVar15 = FUN_080010c4(), iVar15 == 0)) && (*DAT_0801916c == 0)) {
            *pcVar22 = '\0';
            *DAT_08019170 = 1;
            *DAT_08019174 = 1;
          }
          piVar5 = DAT_08019178;
          cVar18 = *(char *)(iVar13 + 0xc);
          if (cVar18 == *(char *)(iVar13 + 0xd)) {
            iVar15 = 0;
            *(bool *)(iVar13 + 0xc) = cVar18 == '\0';
            if (cVar18 == '\0') {
              iVar15 = 0x48;
            }
            *piVar5 = (int)in_stack_0000000c + iVar15 + 0x80;
            FUN_0800fe1c(0);
            *DAT_08019168 = '\0';
LAB_08019112:
            *DAT_08019174 = 1;
            *DAT_08019170 = 1;
          }
        }
      }
      pcVar22 = DAT_08019874;
      if (*(char *)(iVar13 + 0x1d) != '\0') {
        if (*_LAB_080194c0 == 0) {
          if (*_LAB_080194c4 != 0) goto LAB_0801920c;
        }
        else {
          *_LAB_080194c4 = 0;
          *pcVar22 = '\0';
        }
        pcVar22 = DAT_08019878;
        cVar18 = *pcVar23;
        if ((cVar18 - 2U & 0xfd) != 0) {
          if (*DAT_08019878 == '\0') {
            if (*DAT_08019874 != '\0') {
              *DAT_08019878 = '\x01';
              if (cVar18 == '\x05') {
                FUN_0800f7d0();
              }
              if ((*pcVar23 != '\x01') && (*DAT_08019890 == '\0')) {
                FUN_0800fc4c();
                *DAT_08019888 = 1;
              }
            }
          }
          else {
            if (*DAT_08019874 == '\0') {
              if (*DAT_0801987c == 0) {
                *DAT_08019878 = '\0';
              }
            }
            else {
              *DAT_0801987c = 0x32;
            }
            pcVar6 = DAT_08019880;
            if (((cVar18 == '\x01') && (*DAT_0801986c == '\0')) && (*pcVar22 == '\0')) {
              if (*DAT_08019880 == '\0') {
                FUN_08015048();
                if (*(char *)(iVar13 + 0x3f) == '\0') goto LAB_080195f2;
                *DAT_0801988c = *(char *)(iVar13 + 0x3f) * '\n';
              }
              else {
LAB_080195f2:
                FUN_0800f7d0(0);
              }
              *DAT_08019884 = 1;
              *DAT_08019888 = 1;
              *pcVar6 = '\0';
            }
          }
        }
      }
LAB_0801920c:
      unaff_r5 = _LAB_080194c8;
      if ((byte)*_LAB_080194c8 != 0) {
        if ((((*DAT_080194a8 == '\0') && (*_LAB_080194cc == '\0')) &&
            ((*(char *)(iVar13 + 0x25) != '\0' &&
             ((*_LAB_080194d0 == '\0' && (*DAT_080194b4 == '\0' && *_LAB_080194d4 == '\0')))))) &&
           ((*(char *)(*_LAB_080194d8 + 0x32) != '\x04' &&
            (*(char *)(*_LAB_080194dc + 0x32) != '\x04')))) {
          FUN_0800f7d0(5);
        }
        else {
          *_LAB_080194e0 = 1000;
        }
        *(byte *)unaff_r5 = 0;
      }
      pcVar9 = DAT_0801989c;
      puVar3 = _LAB_080194ec;
      pcVar6 = _LAB_080194e8;
      pcVar22 = _LAB_080194e4;
      if ((*_LAB_080194e4 != '\0') && (*pcVar23 == '\x05')) {
        if (*_LAB_080194e8 == '\0') {
          if (((*(char *)(iVar13 + 0x23) == '\0') || (*DAT_08019894 != '\0')) ||
             ((*DAT_08019898 != '\0' || (*DAT_0801989c != '\0')))) {
            *(ushort *)_LAB_080194ec = (ushort)*(byte *)((int)in_stack_0000000c + 0x25) * 10;
            *pcVar6 = '\x01';
            *DAT_0801989c = '\0';
            FUN_080041a4();
            FUN_0800090c();
            FUN_0800078c(0);
          }
          else {
            if ((*(char *)(*DAT_08019870 + 0x32) != '\x04') &&
               (*(char *)(*DAT_080198a0 + 0x32) != '\x04')) {
              FUN_08010464();
            }
            *(ushort *)puVar3 = 10;
            *pcVar9 = '\x01';
          }
        }
        else {
          FUN_080008d0();
          if (*(char *)(iVar13 + 0x1d) != '\0') {
            FUN_08004114(*(undefined2 *)(iVar13 + 0x114),*(undefined2 *)(iVar13 + 0x116));
          }
          if ((((*(char *)(iVar13 + 0x23) != '\0') && (*_LAB_080194d4 == '\0')) &&
              (*_LAB_080194d0 == '\0')) &&
             ((*(char *)(*_LAB_080194d8 + 0x32) != '\x04' &&
              (*(char *)(*_LAB_080194dc + 0x32) != '\x04')))) {
            FUN_08010464();
            *_LAB_080194f0 = 0;
          }
          FUN_080010dc();
          *(ushort *)puVar3 = 10;
          *pcVar6 = '\0';
        }
        *pcVar22 = '\0';
        unaff_r5 = puVar3;
        unaff_r6 = pcVar6;
      }
    }
  } while (*_LAB_080194f4 == '\0');
  *_LAB_080194f4 = '\0';
  if ((*_LAB_080194f8 != '\0') && (*_LAB_080194f8 = '\0', *_LAB_080194fc != '\0')) {
    *_LAB_080194fc = '\0';
    FUN_080046b8(_LAB_08019500);
    *unaff_r7 = *in_stack_0000000c;
    uVar24 = _LAB_08019500;
    unaff_r7[1] = in_stack_0000000c[4];
    unaff_r7[2] = in_stack_0000000c[2];
    unaff_r7[3] = in_stack_0000000c[1];
    unaff_r7[4] = in_stack_0000000c[5];
    unaff_r7[5] = in_stack_0000000c[3];
    FUN_08006c0c(uVar24);
  }
  FUN_0800301c();
  puVar14 = _LAB_08019504;
  *_LAB_08019504 = *_LAB_08019504 + 1;
  if (*(char *)(*_LAB_080194d8 + 0x32) == '\x01') {
    FUN_080041c8(_LAB_08019508[0xc]);
  }
  iVar13 = FUN_08001e48(0);
  if (iVar13 != 0) {
    FUN_0800c148(0);
  }
  FUN_08002cc4();
  FUN_08003808();
  if (*_LAB_0801950c != '\0') {
    FUN_08011214();
  }
  if (*pcVar2 != '\0') goto LAB_080199f8;
  if (((*pcVar23 != '\x05') || (*_LAB_080194e8 == '\0')) && (iVar13 = FUN_08000ed0(), iVar13 == 0))
  {
    FUN_0800da6c();
  }
  if ((*_LAB_08019510 != '\0') && (-1 < (int)((uint)*puVar14 << 0x1f))) {
    FUN_0800d234();
  }
  pcVar6 = _LAB_08019518;
  pcVar22 = _LAB_08019514;
  cVar18 = *_LAB_08019514;
  if (*_LAB_08019518 != '\0') {
    *_LAB_08019518 = '\0';
    FUN_08001b58();
  }
  if (cVar18 != '\0') {
    FUN_0800b0e8();
  }
  if (*pcVar23 == '\x01') {
    cVar18 = *_LAB_0801951c;
    if ((cVar18 != '\0') && (*_LAB_0801951c = cVar18 + -1, cVar18 == '\x01')) {
      FUN_0800f7d0();
      *pcVar6 = '\x01';
      *pcVar22 = '\x01';
    }
    cVar18 = *_LAB_08019520;
    if ((cVar18 != '\0') && (*_LAB_08019520 = cVar18 + -1, cVar18 == '\x01')) {
      FUN_08015048();
      FUN_0800f7d0(0);
      *_LAB_08019524 = 0;
      FUN_080013b4(0);
      *pcVar6 = '\x01';
      *pcVar22 = '\x01';
    }
  }
  iVar13 = FUN_08000ed0();
  pbVar8 = DAT_080198a8;
  pcVar6 = _LAB_08019528;
  if (iVar13 == 0) goto LAB_08019448;
  if (*_LAB_08019528 == '\0') {
    if (*DAT_080198a4 == '\0') {
      if (*DAT_080198a8 == 0) {
        iVar13 = FUN_08004040(0xd);
        if (-1 < iVar13 << 0x10) {
          uVar26 = FUN_08004040(0xe);
          uVar26 = iVar13 << 0x10 & DAT_080198ac | uVar26;
          if (DAT_080198b4 < uVar26 + DAT_080198b0) {
LAB_08019798:
            *DAT_080198c4 = 0;
            FUN_08000922();
            FUN_08003b24();
LAB_080197a6:
            FUN_08000930();
          }
          else {
            cVar18 = *DAT_080198b8;
            if (cVar18 == '\x01') {
LAB_08019724:
              if (DAT_080198bc < uVar26) goto LAB_08019798;
            }
            else {
              if (cVar18 != '\x02') {
                if (cVar18 != '\0') goto LAB_08019728;
                if (*DAT_080198d8 == '\0') goto LAB_08019724;
              }
              if (uVar26 <= DAT_080198bc) goto LAB_08019798;
            }
LAB_08019728:
            uVar21 = *DAT_080198c0;
            *DAT_080198c0 = uVar26;
            pbVar8 = DAT_080198c4;
            uVar17 = (int)(uVar26 - uVar21) >> 0x1f;
            bVar16 = 0;
            if ((int)((uVar26 - uVar21) + uVar17 ^ uVar17) < 100) {
              bVar16 = *DAT_080198c4 + 1;
            }
            *DAT_080198c4 = bVar16;
            FUN_08000922();
            if (bVar16 < 3) goto LAB_080197a6;
            FUN_080007cc(uVar26);
            FUN_08000940(uVar26);
            *DAT_080198c8 = 0xff;
            *DAT_080198cc = -1;
            *pbVar8 = 0;
            *DAT_080198d0 = 0;
            *DAT_080198d4 = 0;
            *DAT_080198a8 = 1;
            if (*DAT_08019898 == '\0') {
              FUN_08001b80(2);
            }
            *pcVar22 = '\x01';
          }
          cVar18 = '\x15';
          goto LAB_08019446;
        }
      }
      else {
        if (*DAT_080198a8 == 1) {
          iVar13 = FUN_0800432c(&stack0x00000038,&stack0x00000028);
          if (iVar13 == 0) goto LAB_08019448;
          FUN_08000698(0x30,0);
          if (iVar13 == 2) {
            iVar13 = FUN_08000f48(in_stack_00000038);
            pbVar10 = DAT_080198c8;
            if (iVar13 != 0xff) {
              *pbVar8 = 2;
              *pbVar10 = (byte)iVar13;
              *DAT_080198cc = '\x02';
              *DAT_080198d0 = 1;
              *DAT_08019884 = 1;
LAB_08019804:
              if (*DAT_08019898 != '\0') {
                cVar18 = '\0';
                pcVar22 = DAT_08019898;
                goto LAB_080197ee;
              }
              FUN_08001b80(2);
              goto LAB_08019448;
            }
          }
          else if ((iVar13 == 1) &&
                  (uVar26 = FUN_08000fa4(in_stack_00000028), pbVar10 = DAT_080198c8, uVar26 != 0xff)
                  ) {
            if ((*DAT_080198c8 == uVar26) && (*DAT_080198cc == '\x01')) {
              bVar16 = *DAT_080198c4;
              *DAT_080198c4 = bVar16 + 1;
              if (1 < (byte)(bVar16 + 1)) {
                *pbVar8 = 2;
                *DAT_080198d0 = 1;
                *DAT_08019884 = 1;
              }
            }
            else {
              *DAT_080198c4 = 0;
            }
            pcVar22 = DAT_080198cc;
            *pbVar10 = (byte)uVar26;
            *pcVar22 = '\x01';
            if (1 < *pbVar8) goto LAB_08019804;
          }
          FUN_08000940(*DAT_080198c0);
          cVar18 = '\x15';
          pcVar22 = DAT_080198dc;
        }
        else {
          cVar18 = '\0';
          pcVar22 = DAT_08019898;
        }
LAB_080197ee:
        *pcVar22 = cVar18;
      }
    }
  }
  else {
    cVar18 = *_LAB_08019528 + -1;
LAB_08019446:
    *pcVar6 = cVar18;
  }
LAB_08019448:
  pcVar22 = _LAB_0801952c;
  if (*_LAB_0801952c != '\0') {
    iVar15 = FUN_08000134('\x12' - *_LAB_0801952c,3);
    iVar13 = _LAB_08019530;
    if (iVar15 << 0x1f < 0) {
      *(undefined4 *)(_LAB_08019530 + 0x28) = 0x2000;
    }
    else {
      *(undefined4 *)(_LAB_08019530 + 0x18) = 0x2000;
    }
    cVar18 = *pcVar22 + -1;
    *pcVar22 = cVar18;
    if (cVar18 == '\0') {
      *(undefined4 *)(iVar13 + 0x28) = 0x2000;
    }
  }
  cVar18 = *_LAB_08019534;
  iVar13 = FUN_08000c0c();
  pbVar8 = _LAB_08019538;
  unaff_r6 = _LAB_08019508;
  pcVar22 = DAT_080194a8;
  if (*DAT_080194a8 == '\0') {
    if (iVar13 == 0 || cVar18 != '\0') {
      *_LAB_08019538 = 0;
      if (*DAT_08019ba8 != '\0') {
        FUN_08013190();
      }
    }
    else {
      bVar16 = *_LAB_08019538;
      *_LAB_08019538 = bVar16 + 1;
      puVar7 = DAT_08019b94;
      if (2 < (byte)(bVar16 + 1)) {
        *pbVar8 = 0;
        *puVar7 = 0;
        *pcVar22 = '\x01';
        *DAT_08019ba4 = unaff_r6[0xd];
        FUN_08015224(0x10);
      }
    }
  }
  else {
    if (iVar13 == 0 || cVar18 != '\0') {
      bVar16 = *_LAB_08019538 + 1;
      if ((2 < bVar16) || (cVar18 != '\0')) {
        *_LAB_08019538 = 0;
        FUN_08015224(0x10,0,0);
        *DAT_08019b88 = 0;
        if ((byte)*DAT_08019b8c != 0x13) {
          *DAT_08019b90 = 1;
        }
        FUN_08003fd8();
        goto LAB_08019904;
      }
    }
    else {
      bVar16 = 0;
    }
    *_LAB_08019538 = bVar16;
  }
LAB_08019904:
  puVar14 = (ushort *)FUN_080009d8();
  if (puVar14 != (ushort *)0x13) {
    *DAT_08019b94 = 0;
  }
  pbVar8 = DAT_08019b98;
  puVar25 = (ushort *)(uint)*DAT_08019b98;
  if (puVar14 == puVar25) {
    uVar12 = *DAT_08019ba0 + 1;
    *DAT_08019ba0 = uVar12;
    puVar7 = DAT_08019c10;
    puVar3 = DAT_08019b8c;
    if (uVar12 == 2) {
      unaff_r5 = DAT_08019b8c;
      if (puVar14 != (ushort *)0x13) goto LAB_08019b38;
      if ((byte)*DAT_08019b8c == 0x13) goto LAB_080199a6;
      FUN_08015224((byte)*DAT_08019b8c,0,*DAT_08019b9c);
      *(byte *)puVar3 = 0x13;
      goto LAB_080199a6;
    }
    if ((uVar12 < 0x28) || (puVar14 == (ushort *)0x13)) goto LAB_080199ac;
    if (uVar12 == 0x28) {
      if (puVar14 != (ushort *)0x10) {
        *DAT_08019b9c = 1;
        FUN_08015224(puVar14,1,1);
      }
      goto LAB_080199ac;
    }
    if ((puVar14 == (ushort *)0xf) && (uVar12 == 100)) {
      *DAT_08019c10 = 1;
      FUN_08015224(0xf,1,1);
      *puVar7 = 0;
      goto LAB_080199ac;
    }
    bVar27 = false;
    if (((*DAT_08019e50 != '\0') && (*DAT_08019e54 == '\0')) && (*DAT_08019e58 != '\x04')) {
      bVar27 = ((uint)puVar25 & 0xfffffffd) == 4;
    }
    uVar26 = 0;
    if (((*DAT_08019e5c == '\x01') && (*DAT_08019e60 != '\0')) && (puVar25 < (ushort *)0x9)) {
      uVar26 = 0x154U >> (int)puVar25 & 1;
    }
    if (((int)puVar25 - 0xbU < 2) || (uVar26 != 0 || bVar27)) {
      *DAT_08019e64 = 1;
      uVar24 = 8;
      if (bVar27) {
        uVar24 = 0x10;
      }
      FUN_08000240(uVar12,uVar24);
      if (extraout_r1 == 0) {
        FUN_08015224(puVar25,1);
      }
    }
    if (*DAT_08019e68 != DAT_08019e6c) goto LAB_080199ac;
    uVar12 = 0x29;
    puVar14 = DAT_08019e68;
  }
  else {
    if ((puVar25 != (ushort *)0x13) && (puVar14 != (ushort *)0x13)) {
      FUN_08015224((byte)*DAT_08019b8c,0,*DAT_08019b9c);
    }
    uVar12 = 0;
    *pbVar8 = (byte)puVar14;
    puVar14 = DAT_08019ba0;
  }
  *puVar14 = uVar12;
LAB_080199ac:
  do {
    pbVar8 = DAT_08019bac;
    cVar18 = unaff_r6[0x40];
    unaff_r5 = (uint *)(uint)*DAT_08019bac;
    if (((((cVar18 == '\x10') || (unaff_r6[0x41] == '\x10')) || (unaff_r6[0x42] == '\x10')) ||
        (unaff_r6[0x43] == '\x10')) && (*(char *)(*DAT_08019e70 + 0x32) == '\x03')) {
      uVar26 = FUN_08000c0c();
      pbVar10 = DAT_08019e7c;
      pbVar8 = DAT_08019e78;
      if ((cVar18 == '\x10') || (unaff_r6[0x41] == '\x10')) {
        uVar17 = *(uint *)(DAT_08019e74 + 0x10) >> 0xf;
LAB_08019cbc:
        uVar17 = ~uVar17 & 1;
      }
      else if ((unaff_r6[0x42] == '\x10') || (uVar17 = 0, unaff_r6[0x43] == '\x10')) {
        uVar17 = *(uint *)(DAT_08019e74 + 0x10) >> 0xe;
        goto LAB_08019cbc;
      }
      if (*DAT_08019e78 == uVar26) {
LAB_08019cca:
        *pbVar10 = 0;
      }
      else {
        bVar16 = *DAT_08019e7c;
        *DAT_08019e7c = bVar16 + 1;
        if (1 < (byte)(bVar16 + 1)) {
          *pbVar8 = (byte)uVar26;
          goto LAB_08019cca;
        }
      }
      pbVar10 = DAT_08019e84;
      pbVar8 = DAT_08019e80;
      unaff_r6 = (char *)(uint)*DAT_08019e78;
      if (*DAT_08019e80 == uVar17) {
LAB_08019cdc:
        *pbVar10 = 0;
      }
      else {
        bVar16 = *DAT_08019e84;
        *DAT_08019e84 = bVar16 + 1;
        if (1 < (byte)(bVar16 + 1)) {
          *pbVar8 = (byte)uVar17;
          goto LAB_08019cdc;
        }
      }
      puVar7 = DAT_08019e9c;
      bVar16 = *pbVar8;
      if (unaff_r5 == (uint *)0x1) {
        unaff_r5 = (uint *)0x0;
        *DAT_08019e9c = 0;
        FUN_080008fc();
        puVar3 = DAT_08019e94;
        puVar25 = DAT_08019e90;
        uVar12 = *DAT_08019e90;
        uVar19 = (ushort)*DAT_08019e94 + 1;
        *(ushort *)DAT_08019e94 = uVar19;
        puVar14 = DAT_08019e8c;
        if (uVar12 <= uVar19) {
          *(ushort *)puVar3 = 0;
          uVar12 = FUN_08000248(*puVar14 + 5,10);
          puVar7 = DAT_08019e98;
          *puVar25 = uVar12;
          *puVar7 = 2;
          FUN_080037a8();
        }
      }
      else if (unaff_r5 == (uint *)0x2) {
        *DAT_08019e9c = 0;
        FUN_080008ec();
        unaff_r5 = DAT_08019e94;
        puVar14 = DAT_08019e90;
        uVar19 = (ushort)*DAT_08019e94 + 1;
        uVar12 = *DAT_08019e90;
        *(ushort *)DAT_08019e94 = uVar19;
        if (uVar12 <= uVar19) {
          if (unaff_r6 == (char *)0x0) {
            if (bVar16 == 0) {
              if (*pcVar23 == '\x01') {
                *puVar7 = 0x50;
              }
              puVar7 = DAT_08019e98;
              *(ushort *)unaff_r5 = 0;
              *puVar7 = 0;
              goto LAB_080199f8;
            }
          }
          else if (bVar16 != 0) {
            bVar16 = *DAT_08019e88 ^ 1;
          }
          *DAT_08019e88 = bVar16;
          sVar11 = FUN_08000248(*DAT_08019e8c + 5,10);
          sVar20 = 1;
          if (bVar16 != 0) {
            sVar20 = 3;
          }
          *puVar14 = sVar11 * sVar20;
          *(ushort *)unaff_r5 = 0;
          goto LAB_08019d6a;
        }
      }
      else if (unaff_r5 == (uint *)0x0) {
        if (unaff_r6 == (char *)0x0) {
          if (bVar16 == 0) goto LAB_080199f8;
LAB_08019cfa:
          unaff_r5 = (uint *)((uint)unaff_r6 ^ 1);
        }
        else if (bVar16 != 0) goto LAB_08019cfa;
        sVar20 = 1;
        *DAT_08019e88 = (byte)unaff_r5 & 1;
        sVar11 = FUN_08000248(*DAT_08019e8c + 5,10);
        if (unaff_r5 != (uint *)0x0) {
          sVar20 = 3;
        }
        *DAT_08019e90 = sVar11 * sVar20;
        *(ushort *)DAT_08019e94 = 0;
LAB_08019d6a:
        *DAT_08019e98 = 1;
        FUN_080037c8();
      }
    }
    else if (unaff_r5 != (uint *)0x0) {
      FUN_080037a8();
      *pbVar8 = 0;
      *DAT_08019bb0 = 0;
      *DAT_08019bb4 = 0;
    }
LAB_080199f8:
    pcVar22 = DAT_08019bb8;
    if (*DAT_08019bb8 == '\0') {
      FUN_08018e5a();
      pcVar22 = extraout_r3;
    }
    pcVar6 = DAT_08019bbc;
    *pcVar22 = '\0';
    pbVar8 = DAT_08019bc0;
    if (*pcVar6 == '\0') {
      *DAT_08019bc0 = 0;
    }
    else {
      bVar16 = *DAT_08019bc0;
      *DAT_08019bc0 = bVar16 + 1;
      if (0x77 < (byte)(bVar16 + 1)) {
        *pbVar8 = 0;
        puVar7 = DAT_08019bc4;
        *pcVar6 = '\0';
        *puVar7 = 1;
      }
    }
    pbVar8 = DAT_08019bcc;
    pcVar22 = DAT_08019bc8;
    if (*DAT_08019bc8 == '\0') {
      *DAT_08019bcc = 0;
    }
    else {
      bVar16 = *DAT_08019bcc;
      *DAT_08019bcc = bVar16 + 1;
      if (0x77 < (byte)(bVar16 + 1)) {
        *pbVar8 = 0;
        *pcVar22 = '\0';
        *DAT_08019bc4 = 1;
      }
    }
    cVar18 = *DAT_08019bd0;
    if ((cVar18 != '\0') && (*DAT_08019bd0 = cVar18 + -1, cVar18 == '\x01')) {
      *DAT_08019bc4 = 1;
    }
    cVar18 = *DAT_08019bd4;
    if ((cVar18 != '\0') && (*DAT_08019bd4 = cVar18 + -1, puVar3 = DAT_08019bdc, cVar18 == '\x01'))
    {
      iVar13 = *DAT_08019bd8;
      if ((*(ushort *)(iVar13 + 0x1e) <= DAT_08019be0) &&
         (((byte)*DAT_08019bdc - 1 < 3 && (FUN_0800c640(), *DAT_08019be4 == '\x02')))) {
        FUN_0800d5bc();
      }
      unaff_r5 = puVar3;
      if (((byte)*puVar3 == 0) || (6 < (uint)*(ushort *)(iVar13 + 0x1e) + DAT_08019be8)) {
        FUN_080103ec();
      }
      else {
        FUN_08010d3c();
      }
    }
    sVar11 = *DAT_08019bec;
    if ((sVar11 == 0) || (*DAT_08019bec = sVar11 + -1, sVar11 != 1)) {
      bVar27 = false;
    }
    else {
      bVar27 = *DAT_08019e5c == '\x01';
    }
    iVar13 = FUN_08001b3c();
    sVar11 = *DAT_08019bf0;
    if ((((((sVar11 != 0) && (*DAT_08019bf4 == '\0')) && (*DAT_08019bf8 == '\0')) &&
         ((*DAT_08019bfc != '\x01' || ((iVar13 != 10 && (1 < iVar13 - 0xcU)))))) &&
        (*DAT_08019bf0 = sVar11 + -1, sVar11 == 1)) && (*(byte *)(DAT_08019c00 + 0x1f) < 0x3d)) {
      FUN_080005b0();
    }
    puVar14 = DAT_08019c04;
    if (*pcVar2 == '\0') break;
    FUN_08002f44(DAT_08019c04);
    if ((*DAT_08019c08 < 0x1f5) && (*puVar14 <= *(ushort *)(DAT_08019c0c + 6))) {
      FUN_08018e5a();
    }
    FUN_08000bf0();
LAB_08019b38:
    *(byte *)unaff_r5 = (byte)puVar14;
    FUN_08015224(puVar14,1,0);
LAB_080199a6:
    *DAT_08019b9c = 0;
  } while( true );
  uVar12 = *puRam0801a158 + 1;
  *puRam0801a158 = uVar12;
  pbVar8 = pbRam0801a15c;
  cVar18 = *pcVar23;
  if ((cVar18 != '\x01') && ((uVar12 & 1) == 0)) {
    uVar26 = *pbRam0801a15c + 1;
    iVar13 = (uint)*pbRam0801a15c * 2 + iRam0801a160;
    *pbRam0801a15c = (byte)uVar26;
    FUN_08002f44(iVar13);
    if (3 < (uVar26 & 0xff)) {
      *pbVar8 = (byte)uVar12 & 1;
    }
    FUN_08003cc0();
  }
  if (((uVar12 & 3) == 0) && ((*pcRam0801a164 != '\0' || (*pcRam0801a168 != '\0')))) {
    *puRam0801a16c = 1;
  }
  pcVar23 = pcRam0801a174;
  if (((*pcRam0801a170 == '\0') && (*pcRam0801a178 == '\0')) &&
     (iVar15 = FUN_08000ed0(), iVar13 = iRam0801a180, iVar15 == 0)) {
    if (((*pcRam0801a17c != '\0') && (cVar1 = *pcRam0801a184, cVar1 != '\0')) &&
       ((*pcVar23 != '\x01' && (*pcRam0801a184 = cVar1 + -1, cVar1 == '\x01')))) {
      *(undefined1 *)(iVar13 + 0x19) = 1;
      *puRam0801a16c = 1;
    }
    if (bVar27) {
      *puRam0801a188 = 0;
      if ((*pcVar23 == '\x01') && ((iVar13 = FUN_08001b3c(), iVar13 == 10 || (iVar13 - 0xcU < 2))))
      {
        FUN_0800397c();
      }
      pcVar22 = pcRam0801a18c;
      if (*pcRam0801a18c != '\0') {
        FUN_0800d5bc(2);
      }
      FUN_080005f4();
      puVar7 = puRam0801a190;
      *pcVar22 = '\0';
      *puVar7 = 0;
      *puRam0801a194 = 1;
      iVar13 = FUN_08000ed0();
      if (iVar13 == 0) {
        FUN_08001b80();
      }
    }
  }
  if (((*pcRam0801a198 == '\0') && (*pcRam0801a19c != '\0')) &&
     (cVar1 = *pcRam0801a19c, *pcRam0801a19c = cVar1 + -1, (char)(cVar1 + -1) == '\0')) {
    FUN_080013b4();
  }
  puVar14 = puRam0801a1a4;
  if (*pcRam0801a1a0 != '\0') {
    uVar12 = *puRam0801a1a4 + 1;
    *puRam0801a1a4 = uVar12;
    if (cVar18 != '\x01') {
      if (0x1d < uVar12) goto LAB_0801a054;
      if (((uVar12 == 0x1d) && (*pcRam0801a164 == '\0')) && (*pcRam0801a1a8 == '\0')) {
        FUN_0800d5bc(4);
      }
    }
  }
LAB_08019fe4:
  iVar13 = FUN_08000ed0();
  if (((iVar13 == 0) || (*pcRam0801a1ac != '\0')) || (bVar16 = *pbRam0801a1b0, 1 < bVar16)) {
    if (*pcRam0801a170 != '\0') {
      *puRam0801a194 = 1;
    }
  }
  else {
    *pcRam0801a1b4 = *pcRam0801a1b4 + '\x01';
    *puRam0801a194 = 1;
    pbVar8 = pbRam0801a1d4;
    if ((bVar16 == 0 && *pcRam0801a1b8 == '\0') && (*pcRam0801a1bc == '\0')) {
      if ((byte)(*pbRam0801a1c0 + 1) < 3) {
        *pbRam0801a1c0 = *pbRam0801a1c0 + 1;
      }
      else {
        *pbRam0801a1c0 = 0;
        *pbVar8 = *pbVar8 ^ 1;
        *puRam0801a1d8 = 0;
        *puRam0801a1dc = 0xffffffff;
        FUN_08000922();
        FUN_08003b24();
        FUN_08000930();
      }
    }
  }
  if (*pcVar23 != '\0') {
    FUN_08018e5a();
  }
  iVar13 = FUN_080010c4();
  if (iVar13 == 0) {
    if (*pcRam0801a1e0 == '\0') goto LAB_0801a0dc;
    *pcRam0801a1e0 = '\0';
    *puRam0801a194 = 1;
    iVar13 = FUN_080010c4();
    if (iVar13 == 0) goto LAB_0801a0dc;
  }
  if ((*pcRam0801a1c4 != '\0') || (*pcRam0801a1c8 != '\0')) goto LAB_0801a0dc;
  FUN_0800dcac(1);
  FUN_08018e5a();
  puVar14 = extraout_r2;
LAB_0801a054:
  *puVar14 = 0;
  if (*pcRam0801a164 == '\0') {
    if (*pcRam0801a1a8 == '\0') {
      FUN_0800d5bc(4);
    }
    if (*pcRam0801a1cc == '\0') {
      *pcVar2 = '\x01';
      FUN_0800f7d0(5);
      if (*(byte *)(iRam0801a1d0 + 0x1f) < 0x3d) {
        FUN_080005b0();
      }
    }
  }
  goto LAB_08019fe4;
LAB_0801a0dc:
  cVar18 = *pcRam0801a1e4;
  if (cVar18 == '\0') {
    FUN_08018e5a();
  }
  pcVar23 = pcRam0801a1e8;
  if (*pcRam0801a1e8 != '\x02') {
    FUN_08018e5a();
    pcVar23 = extraout_r3_00;
  }
  pcVar2 = pcRam0801a1ec;
  uVar26 = (uint)*pcRam0801a1ec;
  if (8 < (int)uVar26) {
    *pcVar23 = '\0';
    FUN_08018e5a();
    do {
                    /* WARNING: Do nothing block with infinite loop */
    } while( true );
  }
  uVar24 = 1;
  if ((uVar26 & 1) != 0) goto LAB_0801a11c;
  if (cVar18 != '\x01') {
    FUN_0800078c(5,uVar26 & 1);
  }
switchD_0801a126_caseD_2:
  do {
    uVar26 = uVar26 + 1;
    *pcVar2 = (char)uVar26;
    FUN_08018e5a();
    uVar24 = extraout_r3_01;
LAB_0801a11c:
  } while ((cVar18 != '\x01') && (FUN_0800078c(5,uVar24), cVar18 != '\x03'));
  switch(uVar26) {
  case 1:
  case 3:
    uVar24 = 5;
    break;
  default:
    goto switchD_0801a126_caseD_2;
  case 5:
    uVar24 = 6;
    break;
  case 7:
    uVar24 = 7;
  }
  FUN_0800d5bc(uVar24);
  goto switchD_0801a126_caseD_2;
}


