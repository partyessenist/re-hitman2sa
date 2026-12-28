// Feed the SDK assembler's unmodified output to the shader build step.
#include <d3dx8.h>
#include <stdio.h>
#include <io.h>
#include <fcntl.h>

int main(int argc, char** argv)
{
    if (argc != 2)
        return 2;
    LPD3DXBUFFER program = 0, errors = 0;
    HRESULT hr = D3DXAssembleShaderFromFileA(argv[1], D3DXASM_DEBUG, 0, &program, &errors);
    if (errors)
    {
        fputs((const char*)errors->GetBufferPointer(), stderr);
        errors->Release();
    }
    if (FAILED(hr))
        return 1;
    _setmode(_fileno(stdout), _O_BINARY);
    size_t count = program->GetBufferSize();
    bool ok = fwrite(program->GetBufferPointer(), 1, count, stdout) == count;
    program->Release();
    return ok ? 0 : 1;
}
