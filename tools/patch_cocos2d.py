#!/usr/bin/env python3
"""Apply minimal C++20/Linux & Open Climb 2 compatibility patches to Cocos2d-x v3.7."""
from pathlib import Path
import sys


def replace_once(path: Path, old: str, new: str, label: str) -> None:
    text = path.read_text(encoding="utf-8")
    if new in text:
        return
    # Normalize CRLF only for matching/writing if needed
    has_crlf = "\r\n" in text
    norm = text.replace("\r\n", "\n")
    if old not in norm:
        print(f"[patch_cocos2d] warning: pattern not found for {label} in {path}", file=sys.stderr)
        return
    norm = norm.replace(old, new, 1)
    if has_crlf:
        norm = norm.replace("\n", "\r\n")
    path.write_text(norm, encoding="utf-8")
    print(f"[patch_cocos2d] patched {label}: {path}")


def main() -> int:
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("third_party/cocos2d-x")
    if not (root / "cocos/cocos2d.h").is_file():
        print(f"[patch_cocos2d] error: {root} does not look like Cocos2d-x v3.7", file=sys.stderr)
        return 1

    # 1. C++20 ordered comparison with nullptr in CCRefPtr.h
    refptr = root / "cocos/base/CCRefPtr.h"
    for op in (">", "<", ">=", "<="):
        replace_once(
            refptr,
            f"inline bool operator {op} (const std::nullptr_t other) const {{ return _ptr {op} other; }}",
            f"inline bool operator {op} (const std::nullptr_t other) const {{ return _ptr {op} static_cast<const T*>(other); }}",
            f"CCRefPtr operator {op}",
        )

    # 2. Missing <cstdlib> in CCAllocatorStrategyDefault.h
    replace_once(
        root / "cocos/base/allocator/CCAllocatorStrategyDefault.h",
        '#include "base/allocator/CCAllocatorBase.h"\n',
        '#include "base/allocator/CCAllocatorBase.h"\n#include <cstdlib>\n',
        "CCAllocatorStrategyDefault <cstdlib>",
    )

    # 3. C++20 removal of std::binary_function in CCString.h
    replace_once(
        root / "cocos/deprecated/CCString.h",
        "struct StringCompare : public std::binary_function<__String *, __String *, bool> {\n    public:",
        "struct StringCompare {\n    public:\n        typedef __String * first_argument_type;\n        typedef __String * second_argument_type;\n        typedef bool result_type;",
        "CCString StringCompare",
    )

    # 4. Guard FT_Stroker_Done / FT_Done_Face when FreeType wasn't initialized
    replace_once(
        root / "cocos/2d/CCFontFreeType.cpp",
        "FontFreeType::~FontFreeType()\n{\n    if (_stroker)\n    {\n        FT_Stroker_Done(_stroker);\n    }\n    if (_fontRef)\n    {\n        FT_Done_Face(_fontRef);\n    }",
        "FontFreeType::~FontFreeType()\n{\n    if (_FTInitialized)\n    {\n        if (_stroker)\n        {\n            FT_Stroker_Done(_stroker);\n        }\n        if (_fontRef)\n        {\n            FT_Done_Face(_fontRef);\n        }\n    }",
        "FontFreeType dtor guard",
    )

    # 5. Enable 3D depth-tested rendering for background armatures (Skin userData 0x4f8)
    replace_once(
        root / "cocos/editor-support/cocostudio/CCSkin.cpp",
        "    _quadCommand.init(_globalZOrder, _texture->getName(), getGLProgramState(), _blendFunc, &_quad, 1, mv, flags);\n    renderer->addCommand(&_quadCommand);",
        "    _quadCommand.init(_globalZOrder, _texture->getName(), getGLProgramState(), _blendFunc, &_quad, 1, mv, flags);\n    if (_userData == reinterpret_cast<void*>(static_cast<uintptr_t>(0x4f8u))) {\n        _quadCommand.set3D(true);\n    }\n    renderer->addCommand(&_quadCommand);",
        "CCSkin 3D depth flag",
    )

    # 6. Preserve scene-graph localZOrder in TRANSPARENT_3D queue
    replace_once(
        root / "cocos/renderer/CCRenderer.cpp",
        "    std::sort(std::begin(_commands[QUEUE_GROUP::TRANSPARENT_3D]), std::end(_commands[QUEUE_GROUP::TRANSPARENT_3D]), compare3DCommand);",
        "    // Deliberately do not sort TRANSPARENT_3D by _depth so localZOrder is preserved alongside GL_DEPTH_TEST.\n    // std::sort(std::begin(_commands[QUEUE_GROUP::TRANSPARENT_3D]), std::end(_commands[QUEUE_GROUP::TRANSPARENT_3D]), compare3DCommand);",
        "CCRenderer TRANSPARENT_3D sort",
    )

    # 7. Resizable desktop window & dynamic framebuffer/window resize handling
    glview = root / "cocos/platform/desktop/CCGLViewImpl-desktop.cpp"
    replace_once(
        glview,
        "    glfwWindowHint(GLFW_RESIZABLE,GL_FALSE);",
        "    glfwWindowHint(GLFW_RESIZABLE,GL_TRUE);",
        "GLViewImpl GLFW_RESIZABLE",
    )
    replace_once(
        glview,
        """void GLViewImpl::onGLFWframebuffersize(GLFWwindow* window, int w, int h)
{
    float frameSizeW = _screenSize.width;
    float frameSizeH = _screenSize.height;
    float factorX = frameSizeW / w * _retinaFactor * _frameZoomFactor;
    float factorY = frameSizeH / h * _retinaFactor * _frameZoomFactor;

    if (fabs(factorX - 0.5f) < FLT_EPSILON && fabs(factorY - 0.5f) < FLT_EPSILON )
    {
        _isInRetinaMonitor = true;
        if (_isRetinaEnabled)
        {
            _retinaFactor = 1;
        }
        else
        {
            _retinaFactor = 2;
        }

        glfwSetWindowSize(window, static_cast<int>(frameSizeW * 0.5f * _retinaFactor * _frameZoomFactor) , static_cast<int>(frameSizeH * 0.5f * _retinaFactor * _frameZoomFactor));
    }
    else if(fabs(factorX - 2.0f) < FLT_EPSILON && fabs(factorY - 2.0f) < FLT_EPSILON)
    {
        _isInRetinaMonitor = false;
        _retinaFactor = 1;
        glfwSetWindowSize(window, static_cast<int>(frameSizeW * _retinaFactor * _frameZoomFactor), static_cast<int>(frameSizeH * _retinaFactor * _frameZoomFactor));
    }
}

void GLViewImpl::onGLFWWindowSizeFunCallback(GLFWwindow *window, int width, int height)
{
    if (_resolutionPolicy != ResolutionPolicy::UNKNOWN)
    {
        updateDesignResolutionSize();
        Director::getInstance()->setViewport();
    }
}""",
        """void GLViewImpl::onGLFWframebuffersize(GLFWwindow* window, int w, int h)
{
    if (w > 0 && h > 0)
    {
        _screenSize.setSize(static_cast<float>(w), static_cast<float>(h));
        if (_resolutionPolicy != ResolutionPolicy::UNKNOWN)
        {
            updateDesignResolutionSize();
            Director::getInstance()->setViewport();
        }
    }
}

void GLViewImpl::onGLFWWindowSizeFunCallback(GLFWwindow *window, int width, int height)
{
    if (width > 0 && height > 0)
    {
        _screenSize.setSize(static_cast<float>(width), static_cast<float>(height));
        if (_resolutionPolicy != ResolutionPolicy::UNKNOWN)
        {
            updateDesignResolutionSize();
            Director::getInstance()->setViewport();
        }
    }
}""",
        "GLViewImpl dynamic resize",
    )

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
