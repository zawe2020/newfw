
void FUN_08001b80(uint param_1)

{
  byte *pbVar1;
  undefined1 *puVar2;
  
  pbVar1 = DAT_08001bb8;
  if (param_1 != 0xff) {
    if (*DAT_08001bb8 != param_1) {
      *DAT_08001bbc = 0;
      *DAT_08001bc0 = 0;
      *DAT_08001bc4 = 0;
      *DAT_08001bc8 = 0;
      *DAT_08001bcc = 0;
      *DAT_08001bd0 = 0;
      FUN_080005f4();
    }
    puVar2 = DAT_08001bd4;
    *pbVar1 = (byte)param_1;
    *puVar2 = 1;
  }
  return;
}


