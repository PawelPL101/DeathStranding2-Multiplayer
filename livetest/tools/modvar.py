import ctypes as c,os
D=c.WinDLL('dbghelp'); H=c.c_void_p(0x4321); P=os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","build","winhttp.dll")
D.SymLoadModuleEx.restype=c.c_uint64; D.SymLoadModuleEx.argtypes=[c.c_void_p,c.c_void_p,c.c_char_p,c.c_char_p,c.c_uint64,c.c_uint32,c.c_void_p,c.c_uint32]
D.SymInitialize.argtypes=[c.c_void_p,c.c_char_p,c.c_int]; D.SymFromName.argtypes=[c.c_void_p,c.c_char_p,c.c_void_p]
D.SymSetOptions(0x12); D.SymInitialize(H,None,0); D.SymLoadModuleEx(H,None,P.encode(),None,0x180000000,0,None,0)
def rva(name):
    b=c.create_string_buffer(88+512); c.c_uint32.from_buffer(b).value=88; c.c_uint32.from_buffer(b,80).value=500
    return c.c_uint64.from_buffer(b,56).value-0x180000000 if D.SymFromName(H,name.encode(),b) else None
S=c.WinDLL('psapi'); S.EnumProcessModulesEx.argtypes=[c.c_void_p,c.c_void_p,c.c_uint32,c.c_void_p,c.c_uint32]; S.GetModuleFileNameExW.argtypes=[c.c_void_p,c.c_void_p,c.c_wchar_p,c.c_uint32]
def dll(M):
    a=(c.c_void_p*600)(); n=c.c_uint32(); S.EnumProcessModulesEx(M.h,a,c.sizeof(a),c.byref(n),3); r=[]
    for m in a[:n.value//8]:
        w=c.create_unicode_buffer(400); S.GetModuleFileNameExW(M.h,m,w,400)
        if w.value.lower().endswith("winhttp.dll") and "system32" not in w.value.lower(): return m
def addr(M,name): return dll(M)+rva(name)
