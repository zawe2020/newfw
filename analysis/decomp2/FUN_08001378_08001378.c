
bool FUN_08001378(void)

{
  bool bVar1;
  
  bVar1 = false;
  if ((*(char *)(DAT_080013ac + 0x1f) != '\0') &&
     (*(char *)(DAT_080013b0 + (uint)*(byte *)(DAT_080013b0 + 0xd) * 0x48 + 0xb2) == '\x04')) {
    bVar1 = *(char *)(DAT_080013b0 + (uint)(*(byte *)(DAT_080013b0 + 0xd) == 0) * 0x48 + 0xb2) !=
            '\x04';
  }
  return bVar1;
}


