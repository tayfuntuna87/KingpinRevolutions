/*
 * Kingpin GLSL Normal Mapping OpenGL32 Wrapper
 * Injects modern GLSL shader pipeline & normal maps into Kingpin (1999)
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbghelp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE1 0x84C1
#define GL_TEXTURE2 0x84C2
#define GL_TEXTURE3 0x84C3
#define GL_TEXTURE4 0x84C4
#define GL_TEXTURE_2D 0x0DE1
#define GL_TRIANGLES 0x0004
#define GL_QUADS 0x0007
#define GL_POLYGON 0x0009
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
#define GL_LINEAR 0x2601
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_REPEAT 0x2901
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803

typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef char GLchar;
typedef float GLfloat;

/* Modern GL Function Pointers */
typedef void (APIENTRY *PFNGLACTIVETEXTUREPROC)(GLenum texture);
typedef GLuint (APIENTRY *PFNGLCREATESHADERPROC)(GLenum type);
typedef void (APIENTRY *PFNGLSHADERSOURCEPROC)(GLuint shader, GLsizei count, const GLchar *const*string, const GLint *length);
typedef void (APIENTRY *PFNGLCOMPILESHADERPROC)(GLuint shader);
typedef void (APIENTRY *PFNGLGETSHADERIVPROC)(GLuint shader, GLenum pname, GLint *params);
typedef void (APIENTRY *PFNGLGETSHADERINFOLOGPROC)(GLuint shader, GLsizei bufSize, GLsizei *length, GLchar *infoLog);
typedef GLuint (APIENTRY *PFNGLCREATEPROGRAMPROC)(void);
typedef void (APIENTRY *PFNGLATTACHSHADERPROC)(GLuint program, GLuint shader);
typedef void (APIENTRY *PFNGLLINKPROGRAMPROC)(GLuint program);
typedef void (APIENTRY *PFNGLGETPROGRAMIVPROC)(GLuint program, GLenum pname, GLint *params);
typedef void (APIENTRY *PFNGLGETPROGRAMINFOLOGPROC)(GLuint program, GLsizei bufSize, GLsizei *length, GLchar *infoLog);
typedef void (APIENTRY *PFNGLUSEPROGRAMPROC)(GLuint program);
typedef GLint (APIENTRY *PFNGLGETUNIFORMLOCATIONPROC)(GLuint program, const GLchar *name);
typedef void (APIENTRY *PFNGLUNIFORM1IPROC)(GLint location, GLint v0);
typedef void (APIENTRY *PFNGLUNIFORM1FPROC)(GLint location, GLfloat v0);
typedef void (APIENTRY *PFNGLUNIFORM3FPROC)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
typedef void (APIENTRY *PFNGLUNIFORMMATRIX4FVPROC)(GLint location, GLsizei count, unsigned char transpose, const GLfloat *value);

static PFNGLACTIVETEXTUREPROC sys_qglActiveTexture = NULL;
static PFNGLCREATESHADERPROC qglCreateShader = NULL;
static PFNGLSHADERSOURCEPROC qglShaderSource = NULL;
static PFNGLCOMPILESHADERPROC qglCompileShader = NULL;
static PFNGLGETSHADERIVPROC qglGetShaderiv = NULL;
static PFNGLGETSHADERINFOLOGPROC qglGetShaderInfoLog = NULL;
static PFNGLCREATEPROGRAMPROC qglCreateProgram = NULL;
static PFNGLATTACHSHADERPROC qglAttachShader = NULL;
static PFNGLLINKPROGRAMPROC qglLinkProgram = NULL;
static PFNGLGETPROGRAMIVPROC qglGetProgramiv = NULL;
static PFNGLGETPROGRAMINFOLOGPROC qglGetProgramInfoLog = NULL;
static PFNGLUSEPROGRAMPROC qglUseProgram = NULL;
static PFNGLGETUNIFORMLOCATIONPROC qglGetUniformLocation = NULL;
static PFNGLUNIFORM1IPROC qglUniform1i = NULL;
static PFNGLUNIFORM1FPROC qglUniform1f = NULL;
static PFNGLUNIFORM3FPROC qglUniform3f = NULL;
static PFNGLUNIFORMMATRIX4FVPROC qglUniformMatrix4fv = NULL;

/* GDI+ */
typedef struct GdiplusStartupInput {
    UINT32 GdiplusVersion;
    void *DebugEventCallback;
    BOOL SuppressBackgroundThread;
    BOOL SuppressExternalCodecs;
} GdiplusStartupInput;

typedef struct BitmapData {
    UINT Width;
    UINT Height;
    INT Stride;
    INT PixelFormat;
    void *Scan0;
    UINT_PTR Reserved;
} BitmapData;

typedef void* GpImage;
typedef void* GpBitmap;

typedef int (WINAPI *GdiplusStartup_t)(ULONG_PTR *token, const GdiplusStartupInput *input, void *output);
typedef int (WINAPI *GdipLoadImageFromFile_t)(const WCHAR *filename, GpImage **image);
typedef int (WINAPI *GdipGetImageWidth_t)(GpImage *image, UINT *width);
typedef int (WINAPI *GdipGetImageHeight_t)(GpImage *image, UINT *height);
typedef int (WINAPI *GdipBitmapLockBits_t)(GpBitmap *bitmap, const void *rect, UINT flags, INT format, BitmapData *lockedBitmapData);
typedef int (WINAPI *GdipBitmapUnlockBits_t)(GpBitmap *bitmap, BitmapData *lockedBitmapData);
typedef int (WINAPI *GdipDisposeImage_t)(GpImage *image);

static GdiplusStartup_t fn_GdiplusStartup = NULL;
static GdipLoadImageFromFile_t fn_GdipLoadImageFromFile = NULL;
/* PAK icinden okunan PNG'ler bellekten yuklenir (IStream, ole32 calisma zamaninda baglanir). */
typedef struct kstream_s kstream_t;
struct kstream_vtbl_s { void *QueryInterface; void *AddRef; ULONG (WINAPI *Release)(kstream_t *); };
struct kstream_s { const struct kstream_vtbl_s *lpVtbl; };
typedef int (WINAPI *GdipLoadImageFromStream_t)(kstream_t *stream, GpImage **image);
typedef HRESULT (WINAPI *CreateStreamOnHGlobal_t)(HGLOBAL h, BOOL del, kstream_t **out);
static GdipLoadImageFromStream_t fn_GdipLoadImageFromStream = NULL;
static CreateStreamOnHGlobal_t fn_CreateStreamOnHGlobal = NULL;
static GdipGetImageWidth_t fn_GdipGetImageWidth = NULL;
static GdipGetImageHeight_t fn_GdipGetImageHeight = NULL;
static GdipBitmapLockBits_t fn_GdipBitmapLockBits = NULL;
static GdipBitmapUnlockBits_t fn_GdipBitmapUnlockBits = NULL;
static GdipDisposeImage_t fn_GdipDisposeImage = NULL;
static ULONG_PTR gdiplusToken = 0;

static FILE *g_log = NULL;
static void LogMsg(const char *fmt, ...) {
    if (!g_log) g_log = fopen("kingpin_normal_map.log", "w");
    if (g_log) {
        va_list args;
        va_start(args, fmt);
        vfprintf(g_log, fmt, args);
        va_end(args);
        fflush(g_log);
    }
}

static HMODULE hSysGL = NULL;

void *sys_GlmfBeginGlsBlock = NULL;
void *sys_GlmfCloseMetaFile = NULL;
void *sys_GlmfEndGlsBlock = NULL;
void *sys_GlmfEndPlayback = NULL;
void *sys_GlmfInitPlayback = NULL;
void *sys_GlmfPlayGlsRecord = NULL;
void *sys_glAccum = NULL;
void *sys_glAlphaFunc = NULL;
void *sys_glAreTexturesResident = NULL;
void *sys_glArrayElement = NULL;
void *sys_glBegin = NULL;
void *sys_glBindTexture = NULL;
void *sys_glBitmap = NULL;
void *sys_glBlendFunc = NULL;
void *sys_glCallList = NULL;
void *sys_glCallLists = NULL;
void *sys_glClear = NULL;
void *sys_glClearAccum = NULL;
void *sys_glClearColor = NULL;
void *sys_glClearDepth = NULL;
void *sys_glClearIndex = NULL;
void *sys_glClearStencil = NULL;
void *sys_glClipPlane = NULL;
void *sys_glColor3b = NULL;
void *sys_glColor3bv = NULL;
void *sys_glColor3d = NULL;
void *sys_glColor3dv = NULL;
void *sys_glColor3f = NULL;
void *sys_glColor3fv = NULL;
void *sys_glColor3i = NULL;
void *sys_glColor3iv = NULL;
void *sys_glColor3s = NULL;
void *sys_glColor3sv = NULL;
void *sys_glColor3ub = NULL;
void *sys_glColor3ubv = NULL;
void *sys_glColor3ui = NULL;
void *sys_glColor3uiv = NULL;
void *sys_glColor3us = NULL;
void *sys_glColor3usv = NULL;
void *sys_glColor4b = NULL;
void *sys_glColor4bv = NULL;
void *sys_glColor4d = NULL;
void *sys_glColor4dv = NULL;
void *sys_glColor4f = NULL;
void *sys_glColor4fv = NULL;
void *sys_glColor4i = NULL;
void *sys_glColor4iv = NULL;
void *sys_glColor4s = NULL;
void *sys_glColor4sv = NULL;
void *sys_glColor4ub = NULL;
void *sys_glColor4ubv = NULL;
void *sys_glColor4ui = NULL;
void *sys_glColor4uiv = NULL;
void *sys_glColor4us = NULL;
void *sys_glColor4usv = NULL;
void *sys_glColorMask = NULL;
void *sys_glColorMaterial = NULL;
void *sys_glColorPointer = NULL;
void *sys_glCopyPixels = NULL;
void *sys_glCopyTexImage1D = NULL;
void *sys_glCopyTexImage2D = NULL;
void *sys_glCopyTexSubImage1D = NULL;
void *sys_glCopyTexSubImage2D = NULL;
void *sys_glCullFace = NULL;
void *sys_glDebugEntry = NULL;
void *sys_glDeleteLists = NULL;
void *sys_glDeleteTextures = NULL;
void *sys_glDepthFunc = NULL;
void *sys_glDepthMask = NULL;
void *sys_glDepthRange = NULL;
void *sys_glDisable = NULL;
void *sys_glDisableClientState = NULL;
void *sys_glDrawArrays = NULL;
void *sys_glDrawBuffer = NULL;
void *sys_glDrawElements = NULL;
void *sys_glDrawPixels = NULL;
void *sys_glEdgeFlag = NULL;
void *sys_glEdgeFlagPointer = NULL;
void *sys_glEdgeFlagv = NULL;
void *sys_glEnable = NULL;
void *sys_glEnableClientState = NULL;
void *sys_glEnd = NULL;
void *sys_glEndList = NULL;
void *sys_glEvalCoord1d = NULL;
void *sys_glEvalCoord1dv = NULL;
void *sys_glEvalCoord1f = NULL;
void *sys_glEvalCoord1fv = NULL;
void *sys_glEvalCoord2d = NULL;
void *sys_glEvalCoord2dv = NULL;
void *sys_glEvalCoord2f = NULL;
void *sys_glEvalCoord2fv = NULL;
void *sys_glEvalMesh1 = NULL;
void *sys_glEvalMesh2 = NULL;
void *sys_glEvalPoint1 = NULL;
void *sys_glEvalPoint2 = NULL;
void *sys_glFeedbackBuffer = NULL;
void *sys_glFinish = NULL;
void *sys_glFlush = NULL;
void *sys_glFogf = NULL;
void *sys_glFogfv = NULL;
void *sys_glFogi = NULL;
void *sys_glFogiv = NULL;
void *sys_glFrontFace = NULL;
void *sys_glFrustum = NULL;
void *sys_glGenLists = NULL;
void *sys_glGenTextures = NULL;
void *sys_glGetBooleanv = NULL;
void *sys_glGetClipPlane = NULL;
void *sys_glGetDoublev = NULL;
void *sys_glGetError = NULL;
void *sys_glGetFloatv = NULL;
void *sys_glGetIntegerv = NULL;
void *sys_glGetLightfv = NULL;
void *sys_glGetLightiv = NULL;
void *sys_glGetMapdv = NULL;
void *sys_glGetMapfv = NULL;
void *sys_glGetMapiv = NULL;
void *sys_glGetMaterialfv = NULL;
void *sys_glGetMaterialiv = NULL;
void *sys_glGetPixelMapfv = NULL;
void *sys_glGetPixelMapuiv = NULL;
void *sys_glGetPixelMapusv = NULL;
void *sys_glGetPointerv = NULL;
void *sys_glGetPolygonStipple = NULL;
void *sys_glGetString = NULL;
void *sys_glGetTexEnvfv = NULL;
void *sys_glGetTexEnviv = NULL;
void *sys_glGetTexGendv = NULL;
void *sys_glGetTexGenfv = NULL;
void *sys_glGetTexGeniv = NULL;
void *sys_glGetTexImage = NULL;
void *sys_glGetTexLevelParameterfv = NULL;
void *sys_glGetTexLevelParameteriv = NULL;
void *sys_glGetTexParameterfv = NULL;
void *sys_glGetTexParameteriv = NULL;
void *sys_glHint = NULL;
void *sys_glIndexMask = NULL;
void *sys_glIndexPointer = NULL;
void *sys_glIndexd = NULL;
void *sys_glIndexdv = NULL;
void *sys_glIndexf = NULL;
void *sys_glIndexfv = NULL;
void *sys_glIndexi = NULL;
void *sys_glIndexiv = NULL;
void *sys_glIndexs = NULL;
void *sys_glIndexsv = NULL;
void *sys_glIndexub = NULL;
void *sys_glIndexubv = NULL;
void *sys_glInitNames = NULL;
void *sys_glInterleavedArrays = NULL;
void *sys_glIsEnabled = NULL;
void *sys_glIsList = NULL;
void *sys_glIsTexture = NULL;
void *sys_glLightModelf = NULL;
void *sys_glLightModelfv = NULL;
void *sys_glLightModeli = NULL;
void *sys_glLightModeliv = NULL;
void *sys_glLightf = NULL;
void *sys_glLightfv = NULL;
void *sys_glLighti = NULL;
void *sys_glLightiv = NULL;
void *sys_glLineStipple = NULL;
void *sys_glLineWidth = NULL;
void *sys_glListBase = NULL;
void *sys_glLoadIdentity = NULL;
void *sys_glLoadMatrixd = NULL;
void *sys_glLoadMatrixf = NULL;
void *sys_glLoadName = NULL;
void *sys_glLogicOp = NULL;
void *sys_glMap1d = NULL;
void *sys_glMap1f = NULL;
void *sys_glMap2d = NULL;
void *sys_glMap2f = NULL;
void *sys_glMapGrid1d = NULL;
void *sys_glMapGrid1f = NULL;
void *sys_glMapGrid2d = NULL;
void *sys_glMapGrid2f = NULL;
void *sys_glMaterialf = NULL;
void *sys_glMaterialfv = NULL;
void *sys_glMateriali = NULL;
void *sys_glMaterialiv = NULL;
void *sys_glMatrixMode = NULL;
void *sys_glMultMatrixd = NULL;
void *sys_glMultMatrixf = NULL;
void *sys_glNewList = NULL;
void *sys_glNormal3b = NULL;
void *sys_glNormal3bv = NULL;
void *sys_glNormal3d = NULL;
void *sys_glNormal3dv = NULL;
void *sys_glNormal3f = NULL;
void *sys_glNormal3fv = NULL;
void *sys_glNormal3i = NULL;
void *sys_glNormal3iv = NULL;
void *sys_glNormal3s = NULL;
void *sys_glNormal3sv = NULL;
void *sys_glNormalPointer = NULL;
void *sys_glOrtho = NULL;
void *sys_glPassThrough = NULL;
void *sys_glPixelMapfv = NULL;
void *sys_glPixelMapuiv = NULL;
void *sys_glPixelMapusv = NULL;
void *sys_glPixelStoref = NULL;
void *sys_glPixelStorei = NULL;
void *sys_glPixelTransferf = NULL;
void *sys_glPixelTransferi = NULL;
void *sys_glPixelZoom = NULL;
void *sys_glPointSize = NULL;
void *sys_glPolygonMode = NULL;
void *sys_glPolygonOffset = NULL;
void *sys_glPolygonStipple = NULL;
void *sys_glPopAttrib = NULL;
void *sys_glPopClientAttrib = NULL;
void *sys_glPopMatrix = NULL;
void *sys_glPopName = NULL;
void *sys_glPrioritizeTextures = NULL;
void *sys_glPushAttrib = NULL;
void *sys_glPushClientAttrib = NULL;
void *sys_glPushMatrix = NULL;
void *sys_glPushName = NULL;
void *sys_glRasterPos2d = NULL;
void *sys_glRasterPos2dv = NULL;
void *sys_glRasterPos2f = NULL;
void *sys_glRasterPos2fv = NULL;
void *sys_glRasterPos2i = NULL;
void *sys_glRasterPos2iv = NULL;
void *sys_glRasterPos2s = NULL;
void *sys_glRasterPos2sv = NULL;
void *sys_glRasterPos3d = NULL;
void *sys_glRasterPos3dv = NULL;
void *sys_glRasterPos3f = NULL;
void *sys_glRasterPos3fv = NULL;
void *sys_glRasterPos3i = NULL;
void *sys_glRasterPos3iv = NULL;
void *sys_glRasterPos3s = NULL;
void *sys_glRasterPos3sv = NULL;
void *sys_glRasterPos4d = NULL;
void *sys_glRasterPos4dv = NULL;
void *sys_glRasterPos4f = NULL;
void *sys_glRasterPos4fv = NULL;
void *sys_glRasterPos4i = NULL;
void *sys_glRasterPos4iv = NULL;
void *sys_glRasterPos4s = NULL;
void *sys_glRasterPos4sv = NULL;
void *sys_glReadBuffer = NULL;
void *sys_glReadPixels = NULL;
void *sys_glRectd = NULL;
void *sys_glRectdv = NULL;
void *sys_glRectf = NULL;
void *sys_glRectfv = NULL;
void *sys_glRecti = NULL;
void *sys_glRectiv = NULL;
void *sys_glRects = NULL;
void *sys_glRectsv = NULL;
void *sys_glRenderMode = NULL;
void *sys_glRotated = NULL;
void *sys_glRotatef = NULL;
void *sys_glScaled = NULL;
void *sys_glScalef = NULL;
void *sys_glScissor = NULL;
void *sys_glSelectBuffer = NULL;
void *sys_glShadeModel = NULL;
void *sys_glStencilFunc = NULL;
void *sys_glStencilMask = NULL;
void *sys_glStencilOp = NULL;
void *sys_glTexCoord1d = NULL;
void *sys_glTexCoord1dv = NULL;
void *sys_glTexCoord1f = NULL;
void *sys_glTexCoord1fv = NULL;
void *sys_glTexCoord1i = NULL;
void *sys_glTexCoord1iv = NULL;
void *sys_glTexCoord1s = NULL;
void *sys_glTexCoord1sv = NULL;
void *sys_glTexCoord2d = NULL;
void *sys_glTexCoord2dv = NULL;
void *sys_glTexCoord2f = NULL;
void *sys_glTexCoord2fv = NULL;
void *sys_glTexCoord2i = NULL;
void *sys_glTexCoord2iv = NULL;
void *sys_glTexCoord2s = NULL;
void *sys_glTexCoord2sv = NULL;
void *sys_glTexCoord3d = NULL;
void *sys_glTexCoord3dv = NULL;
void *sys_glTexCoord3f = NULL;
void *sys_glTexCoord3fv = NULL;
void *sys_glTexCoord3i = NULL;
void *sys_glTexCoord3iv = NULL;
void *sys_glTexCoord3s = NULL;
void *sys_glTexCoord3sv = NULL;
void *sys_glTexCoord4d = NULL;
void *sys_glTexCoord4dv = NULL;
void *sys_glTexCoord4f = NULL;
void *sys_glTexCoord4fv = NULL;
void *sys_glTexCoord4i = NULL;
void *sys_glTexCoord4iv = NULL;
void *sys_glTexCoord4s = NULL;
void *sys_glTexCoord4sv = NULL;
void *sys_glTexCoordPointer = NULL;
void *sys_glTexEnvf = NULL;
void *sys_glTexEnvfv = NULL;
void *sys_glTexEnvi = NULL;
void *sys_glTexEnviv = NULL;
void *sys_glTexGend = NULL;
void *sys_glTexGendv = NULL;
void *sys_glTexGenf = NULL;
void *sys_glTexGenfv = NULL;
void *sys_glTexGeni = NULL;
void *sys_glTexGeniv = NULL;
void *sys_glTexImage1D = NULL;
void *sys_glTexImage2D = NULL;
void *sys_glTexParameterf = NULL;
void *sys_glTexParameterfv = NULL;
void *sys_glTexParameteri = NULL;
void *sys_glTexParameteriv = NULL;
void *sys_glTexSubImage1D = NULL;
void *sys_glTexSubImage2D = NULL;
void *sys_glTranslated = NULL;
void *sys_glTranslatef = NULL;
void *sys_glVertex2d = NULL;
void *sys_glVertex2dv = NULL;
void *sys_glVertex2f = NULL;
void *sys_glVertex2fv = NULL;
void *sys_glVertex2i = NULL;
void *sys_glVertex2iv = NULL;
void *sys_glVertex2s = NULL;
void *sys_glVertex2sv = NULL;
void *sys_glVertex3d = NULL;
void *sys_glVertex3dv = NULL;
void *sys_glVertex3f = NULL;
void *sys_glVertex3fv = NULL;
void *sys_glVertex3i = NULL;
void *sys_glVertex3iv = NULL;
void *sys_glVertex3s = NULL;
void *sys_glVertex3sv = NULL;
void *sys_glVertex4d = NULL;
void *sys_glVertex4dv = NULL;
void *sys_glVertex4f = NULL;
void *sys_glVertex4fv = NULL;
void *sys_glVertex4i = NULL;
void *sys_glVertex4iv = NULL;
void *sys_glVertex4s = NULL;
void *sys_glVertex4sv = NULL;
void *sys_glVertexPointer = NULL;
void *sys_glViewport = NULL;
void *sys_wglChoosePixelFormat = NULL;
void *sys_wglCopyContext = NULL;
void *sys_wglCreateContext = NULL;
void *sys_wglCreateLayerContext = NULL;
void *sys_wglDeleteContext = NULL;
void *sys_wglDescribeLayerPlane = NULL;
void *sys_wglDescribePixelFormat = NULL;
void *sys_wglGetCurrentContext = NULL;
void *sys_wglGetCurrentDC = NULL;
void *sys_wglGetDefaultProcAddress = NULL;
void *sys_wglGetLayerPaletteEntries = NULL;
void *sys_wglGetPixelFormat = NULL;
void *sys_wglGetProcAddress = NULL;
void *sys_wglMakeCurrent = NULL;
void *sys_wglRealizeLayerPalette = NULL;
void *sys_wglSetLayerPaletteEntries = NULL;
void *sys_wglSetPixelFormat = NULL;
void *sys_wglShareLists = NULL;
void *sys_wglSwapBuffers = NULL;
void *sys_wglSwapLayerBuffers = NULL;
void *sys_wglSwapMultipleBuffers = NULL;
void *sys_wglUseFontBitmapsA = NULL;
void *sys_wglUseFontBitmapsW = NULL;
void *sys_wglUseFontOutlinesA = NULL;
void *sys_wglUseFontOutlinesW = NULL;

typedef struct {
    const char *stem;
    const char *rel_path;
} norm_reg_entry_t;

static const norm_reg_entry_t g_normal_registry[] = {

    {"0_clip", "main/hires/textures/common/0_clip_norm.png"},
    {"0_hint", "main/hires/textures/common/0_hint_norm.png"},
    {"0_origin", "main/hires/textures/common/0_origin_norm.png"},
    {"0_trigger", "main/hires/textures/common/0_trigger_norm.png"},
    {"alfa_v1", "main/hires/textures/sprites/alfa_v1_norm.png"},
    {"b_mf_v2", "main/hires/textures/bricks/b_mf_v2_norm.png"},
    {"b_mf_v2a", "main/hires/textures/bricks/b_mf_v2a_norm.png"},
    {"b_mf_v3", "main/hires/textures/bricks/b_mf_v3_norm.png"},
    {"b_mf_v5", "main/hires/textures/bricks/b_mf_v5_norm.png"},
    {"b_pv_v1c", "main/hires/textures/bricks/b_pv_v1c_norm.png"},
    {"b_sr_20", "main/hires/textures/bricks/b_sr_20_norm.png"},
    {"b_sr_20a", "main/hires/textures/bricks/b_sr_20a_norm.png"},
    {"b_sr_20ag", "main/hires/textures/bricks/b_sr_20ag_norm.png"},
    {"b_sr_20ap", "main/hires/textures/bricks/b_sr_20ap_norm.png"},
    {"b_sr_20b", "main/hires/textures/bricks/b_sr_20b_norm.png"},
    {"b_sr_21", "main/hires/textures/bricks/b_sr_21_norm.png"},
    {"b_sr_22", "main/hires/textures/bricks/b_sr_22_norm.png"},
    {"b_sr_23", "main/hires/textures/bricks/b_sr_23_norm.png"},
    {"b_sr_24", "main/hires/textures/bricks/b_sr_24_norm.png"},
    {"b_sr_26", "main/hires/textures/bricks/b_sr_26_norm.png"},
    {"b_sr_v12", "main/hires/textures/bricks/b_sr_v12_norm.png"},
    {"barrel_v2", "main/hires/textures/props/barrel_v2_norm.png"},
    {"barrel_v3t", "main/hires/textures/props/barrel_v3t_norm.png"},
    {"barrel_v4", "main/hires/textures/props/barrel_v4_norm.png"},
    {"bld_rc_c2", "main/hires/textures/props/bld_rc_c2_norm.png"},
    {"bld_rc_c4", "main/hires/textures/props/bld_rc_c4_norm.png"},
    {"bo_pv_c1", "main/hires/textures/props/bo_pv_c1_norm.png"},
    {"bo_pv_c2", "main/hires/textures/props/bo_pv_c2_norm.png"},
    {"bo_pv_c3", "main/hires/textures/props/bo_pv_c3_norm.png"},
    {"box_c_m5", "main/hires/textures/props/box_c_m5_norm.png"},
    {"box_c_m6", "main/hires/textures/props/box_c_m6_norm.png"},
    {"box_sr_m11", "main/hires/textures/props/box_sr_m11_norm.png"},
    {"box_sr_m13", "main/hires/textures/props/box_sr_m13_norm.png"},
    {"box_sr_m14", "main/hires/textures/props/box_sr_m14_norm.png"},
    {"box_sr_m15", "main/hires/textures/props/box_sr_m15_norm.png"},
    {"box_sr_m5", "main/hires/textures/props/box_sr_m5_norm.png"},
    {"box_sr_m6", "main/hires/textures/props/box_sr_m6_norm.png"},
    {"box_w_m1", "main/hires/textures/props/box_w_m1_norm.png"},
    {"box_w_m1a", "main/hires/textures/props/box_w_m1a_norm.png"},
    {"box_w_m2", "main/hires/textures/props/box_w_m2_norm.png"},
    {"break_wd2", "main/hires/textures/fx/break_wd2_norm.png"},
    {"c_pv_m2", "main/hires/textures/bricks/c_pv_m2_norm.png"},
    {"c_pv_m2", "main/hires/textures/floors/c_pv_m2_norm.png"},
    {"c_pv_m2gg", "main/hires/textures/bricks/c_pv_m2gg_norm.png"},
    {"c_pv_m2pp", "main/hires/textures/bricks/c_pv_m2pp_norm.png"},
    {"c_sr_m2", "main/hires/textures/bricks/c_sr_m2_norm.png"},
    {"c_sr_m3a", "main/hires/textures/bricks/c_sr_m3a_norm.png"},
    {"c_sr_m3ba", "main/hires/textures/bricks/c_sr_m3ba_norm.png"},
    {"c_sr_m8d", "main/hires/textures/bricks/c_sr_m8d_norm.png"},
    {"c_sr_m8e", "main/hires/textures/bricks/c_sr_m8e_norm.png"},
    {"c_sr_m9a", "main/hires/textures/bricks/c_sr_m9a_norm.png"},
    {"c_sr_mb1", "main/hires/textures/bricks/c_sr_mb1_norm.png"},
    {"callbox4", "main/hires/textures/props/callbox4_norm.png"},
    {"dr_pv_m1", "main/hires/textures/floors/dr_pv_m1_norm.png"},
    {"dr_pv_ma1", "main/hires/textures/floors/dr_pv_ma1_norm.png"},
    {"dr_pv_vv1d", "main/hires/textures/floors/dr_pv_vv1d_norm.png"},
    {"dr_sr_mm8", "main/hires/textures/floors/dr_sr_mm8_norm.png"},
    {"dr_st_m1d", "main/hires/textures/floors/dr_st_m1d_norm.png"},
    {"dr_st_m3", "main/hires/textures/floors/dr_st_m3_norm.png"},
    {"dump_m1a", "main/hires/textures/props/dump_m1a_norm.png"},
    {"dump_m2a", "main/hires/textures/props/dump_m2a_norm.png"},
    {"dump_m4a", "main/hires/textures/props/dump_m4a_norm.png"},
    {"fenc_ms", "main/hires/textures/sprites/fenc_ms_norm.png"},
    {"filec_m1", "main/hires/textures/props/filec_m1_norm.png"},
    {"fl_pv_m13", "main/hires/textures/floors/fl_pv_m13_norm.png"},
    {"fl_pv_m13a", "main/hires/textures/floors/fl_pv_m13a_norm.png"},
    {"fl_pv_m13b", "main/hires/textures/floors/fl_pv_m13b_norm.png"},
    {"grate_a_m1a", "main/hires/textures/sprites/grate_a_m1a_norm.png"},
    {"li_mf_v12c", "main/hires/textures/common/li_mf_v12c_norm.png"},
    {"li_mf_v16", "main/hires/textures/common/li_mf_v16_norm.png"},
    {"li_pv_v7", "main/hires/textures/common/li_pv_v7_norm.png"},
    {"li_sr_m17", "main/hires/textures/common/li_sr_m17_norm.png"},
    {"li_sr_m19", "main/hires/textures/common/li_sr_m19_norm.png"},
    {"li_sr_mst2", "main/hires/textures/common/li_sr_mst2_norm.png"},
    {"li_sr_v13", "main/hires/textures/common/li_sr_v13_norm.png"},
    {"li_sr_v17", "main/hires/textures/common/li_sr_v17_norm.png"},
    {"li_sr_v27", "main/hires/textures/common/li_sr_v27_norm.png"},
    {"locker_m1", "main/hires/textures/props/locker_m1_norm.png"},
    {"m_hl_c10b", "main/hires/textures/metals/m_hl_c10b_norm.png"},
    {"m_pv_v3", "main/hires/textures/metals/m_pv_v3_norm.png"},
    {"m_pv_v4a", "main/hires/textures/metals/m_pv_v4a_norm.png"},
    {"m_pv_v5", "main/hires/textures/metals/m_pv_v5_norm.png"},
    {"mb_grate_2", "main/hires/textures/sprites/mb_grate_2_norm.png"},
    {"mt_pv_m10am", "main/hires/textures/metals/mt_pv_m10am_norm.png"},
    {"mt_pv_m11m", "main/hires/textures/metals/mt_pv_m11m_norm.png"},
    {"mt_pv_m14", "main/hires/textures/metals/mt_pv_m14_norm.png"},
    {"mt_pv_m16k", "main/hires/textures/metals/mt_pv_m16k_norm.png"},
    {"mt_pv_m1cm", "main/hires/textures/metals/mt_pv_m1cm_norm.png"},
    {"mt_pv_m26", "main/hires/textures/metals/mt_pv_m26_norm.png"},
    {"mt_pv_m26y", "main/hires/textures/metals/mt_pv_m26y_norm.png"},
    {"mt_pv_m2am", "main/hires/textures/metals/mt_pv_m2am_norm.png"},
    {"mt_pv_m7bm", "main/hires/textures/metals/mt_pv_m7bm_norm.png"},
    {"mt_pv_m7m", "main/hires/textures/metals/mt_pv_m7m_norm.png"},
    {"mt_pv_v4b", "main/hires/textures/metals/mt_pv_v4b_norm.png"},
    {"mt_sr_b1a", "main/hires/textures/metals/mt_sr_b1a_norm.png"},
    {"mt_sr_b1b", "main/hires/textures/metals/mt_sr_b1b_norm.png"},
    {"mt_sr_m7", "main/hires/textures/metals/mt_sr_m7_norm.png"},
    {"mt_sr_mn6", "main/hires/textures/metals/mt_sr_mn6_norm.png"},
    {"mt_sr_mn7", "main/hires/textures/metals/mt_sr_mn7_norm.png"},
    {"mt_sr_mn8", "main/hires/textures/metals/mt_sr_mn8_norm.png"},
    {"mt_sr_v17", "main/hires/textures/metals/mt_sr_v17_norm.png"},
    {"mt_sr_v19", "main/hires/textures/metals/mt_sr_v19_norm.png"},
    {"mt_sr_v20", "main/hires/textures/metals/mt_sr_v20_norm.png"},
    {"ne_pv_c03", "main/hires/textures/props2/ne_pv_C03_norm.png"},
    {"pawn_s", "main/hires/textures/props/pawn_s_norm.png"},
    {"pawn_s1", "main/hires/textures/props/pawn_s1_norm.png"},
    {"pawn_sb", "main/hires/textures/props/pawn_sb_norm.png"},
    {"rail_sr_m1", "main/hires/textures/sprites/rail_sr_m1_norm.png"},
    {"rail_v1", "main/hires/textures/sprites/rail_v1_norm.png"},
    {"rail_v2", "main/hires/textures/sprites/rail_v2_norm.png"},
    {"rf_sr_m1", "main/hires/textures/floors/rf_sr_m1_norm.png"},
    {"s_sr_m12a", "main/hires/textures/bricks/s_sr_m12a_norm.png"},
    {"s_sr_m12ab", "main/hires/textures/bricks/s_sr_m12ab_norm.png"},
    {"s_sr_m6", "main/hires/textures/bricks/s_sr_m6_norm.png"},
    {"safe", "main/hires/textures/props/safe_norm.png"},
    {"safe_w", "main/hires/textures/props/safe_w_norm.png"},
    {"sail_v", "main/hires/textures/props2/sail_v_norm.png"},
    {"sg_sr_2a", "main/hires/textures/props/sg_sr_2a_norm.png"},
    {"sg_sr_mn10", "main/hires/textures/props/sg_sr_mn10_norm.png"},
    {"sg_sr_mn7", "main/hires/textures/props/sg_sr_mn7_norm.png"},
    {"si_rc_c13", "main/hires/textures/props/si_rc_c13_norm.png"},
    {"si_sewer1", "main/hires/textures/props2/si_sewer1_norm.png"},
    {"si_sewer2", "main/hires/textures/props2/si_sewer2_norm.png"},
    {"si_sr_m2cc", "main/hires/textures/props2/si_sr_m2cc_norm.png"},
    {"si_sr_m3cc", "main/hires/textures/props2/si_sr_m3cc_norm.png"},
    {"si_st_m1a", "main/hires/textures/props2/si_st_m1a_norm.png"},
    {"si_st_m1b", "main/hires/textures/props2/si_st_m1b_norm.png"},
    {"si_st_m2a", "main/hires/textures/props2/si_st_m2a_norm.png"},
    {"si_st_m2b", "main/hires/textures/props2/si_st_m2b_norm.png"},
    {"si_st_m3a", "main/hires/textures/props2/si_st_m3a_norm.png"},
    {"sign_v1", "main/hires/textures/props/sign_v1_norm.png"},
    {"sign_v2", "main/hires/textures/props/sign_v2_norm.png"},
    {"skyln_m1", "main/hires/textures/sprites/skyln_m1_norm.png"},
    {"speaker1", "main/hires/textures/props2/speaker1_norm.png"},
    {"stove_pv_v", "main/hires/textures/props2/stove_pv_v_norm.png"},
    {"stove_pv_v2", "main/hires/textures/props2/stove_pv_v2_norm.png"},
    {"stove_pv_v3", "main/hires/textures/props2/stove_pv_v3_norm.png"},
    {"w_sr_ba12", "main/hires/textures/props/w_sr_ba12_norm.png"},
    {"w_sr_ba7b", "main/hires/textures/props/w_sr_ba7b_norm.png"},
    {"w_sr_m4a", "main/hires/textures/props/w_sr_m4a_norm.png"},
    {"w_sr_m6d", "main/hires/textures/props/w_sr_m6d_norm.png"},
    {"w_sr_m6e", "main/hires/textures/props/w_sr_m6e_norm.png"},
    {"w_sr_v1", "main/hires/textures/props/w_sr_v1_norm.png"},
    {"wd_sr_m3a", "main/hires/textures/wood/wd_sr_m3a_norm.png"},
    {"wd_sr_v1", "main/hires/textures/wood/wd_sr_v1_norm.png"},
    {"wd_sr_v8", "main/hires/textures/wood/wd_sr_v8_norm.png"},
    {"wd_st_m2", "main/hires/textures/wood/wd_st_m2_norm.png"},
    {"wd_st_m3", "main/hires/textures/wood/wd_st_m3_norm.png"},
};
#define NUM_NORMAL_ENTRIES 148


typedef struct kp_image_s {
    char name[64];
    unsigned char pad1[28];
    int texnum;
    unsigned char pad2[28];
} kp_image_t;

#define MAX_TRACKED_TEXTURES 4096
static GLuint g_normal_map_for_tex[MAX_TRACKED_TEXTURES];
static int g_checked_for_tex[MAX_TRACKED_TEXTURES];
static unsigned char g_has_wetmask[MAX_TRACKED_TEXTURES];
static float g_is_floor_for_tex[MAX_TRACKED_TEXTURES];
static float g_is_metal_for_tex[MAX_TRACKED_TEXTURES];

static GLuint g_normal_program = 0;
static GLuint g_default_normal_tex = 0;
static GLint loc_diffuse = -1;
static GLint loc_lightmap = -1;
static GLint loc_normalmap = -1;
static GLint loc_normal_scale = -1;
static GLint loc_lightdir = -1;
static GLint loc_is_floor = -1;
static GLint loc_is_metal = -1;
static GLint loc_wetmask = -1;

static GLuint g_current_tex0 = 0;
static GLuint g_current_tex1 = 0;
static GLenum g_active_unit = GL_TEXTURE0;
static BOOL g_unit1_enabled = FALSE;
static BOOL g_shader_active = FALSE;
static BOOL g_actor_shader_active = FALSE;
static GLuint g_actor_program = 0;
static GLint g_actor_diffuse=-1, g_actor_fogmode=-1, g_actor_flash=-1;
static unsigned char g_actor_tex_class[MAX_TRACKED_TEXTURES];
static unsigned char g_water_tex_class[MAX_TRACKED_TEXTURES];
static GLuint g_water_program=0,g_water_scene=0;
static int g_water_width=0,g_water_height=0,g_water_captured=0,g_water_active=0;
static GLint g_water_old2=0,g_water_old3=0,g_water_old4=0;
static HGLRC g_wrapper_context = NULL;
/* Previous-frame scene samples; set ARKA_SSR=0 to disable. */
static GLuint g_ssr_color = 0, g_ssr_depth = 0;
static int g_ssr_mode = -1, g_ssr_width = 0, g_ssr_height = 0;
static int g_ssr_frame_world = 0, g_ssr_history = 0;
static int g_ssr_captured_this_frame = 0;
static GLint g_old_tex2=0, g_old_tex3=0, g_old_tex4=0;
static int g_ssr_bound=0;
static float g_ssr_view[16], g_ssr_inv_view[16], g_ssr_prev_view[16], g_ssr_proj[16], g_ssr_prev_proj[16], g_ssr_prev_inv_proj[16];
static GLint g_ssr_world_vp[4], g_ssr_prev_vp[4];
static GLint loc_ssr_color = -1, loc_ssr_depth = -1, loc_ssr_enabled = -1, loc_ssr_size = -1, loc_ssr_prev_view = -1, loc_ssr_inv_view = -1, loc_ssr_prev_proj = -1, loc_ssr_prev_inv_proj = -1;
static GLint loc_flashlight = -1;

static int GetFlashlightState(void) {
    char env_fl[8];
    if (GetEnvironmentVariableA("ARKA_FLASHLIGHT", env_fl, sizeof(env_fl)) > 0) {
        if (env_fl[0] == '1') return 1;
        if (env_fl[0] == '0') return 0;
    }

    HMODULE hGame = GetModuleHandleA("gamex86.dll");
    if (hGame) {
        typedef int (*pfnGetFlashlight_t)(void);
        static pfnGetFlashlight_t s_pfn = NULL;
        static HMODULE s_lastHGame = NULL;
        if (hGame != s_lastHGame) {
            s_pfn = (pfnGetFlashlight_t)GetProcAddress(hGame, "GetGameFlashlightState");
            s_lastHGame = hGame;
            LogMsg("[FLASHLIGHT] Bound GetGameFlashlightState: %p\n", s_pfn);
        }
        if (s_pfn) {
            return s_pfn();
        }
    }
    return 0;
}


/* Reload depth of field: the camera projection and scene are captured before HUD. */
static GLuint g_dof_program = 0;
static float g_dof_strength = 0.0f;
static float g_dof_focus_start = 80.0f;
static DWORD g_dof_last_time = 0;
static int ReloadState(void) {
    char test[8];
    if (GetEnvironmentVariableA("ARKA_DOF_TEST", test, sizeof(test)) && (test[0] == '1' || test[0] == '2')) return test[0] - '0';
    HMODULE h = GetModuleHandleA("gamex86.dll");
    typedef int (*reload_fn)(void);
    reload_fn fn = h ? (reload_fn)GetProcAddress(h,"GetGameReloadState") : NULL;
    return fn ? fn() : 0;
}
static void DrawReloadDOF(void) {
    static const char *vs = "#version 120\nvoid main(){gl_Position=gl_Vertex; gl_TexCoord[0]=gl_MultiTexCoord0;}\n";
    static const char *fs =
      "#version 120\nuniform sampler2D scene; uniform sampler2D dep; uniform vec3 params; uniform vec3 projection; uniform float focusStart;\n"
      "float dist(vec2 uv){float z=texture2D(dep,clamp(uv,0.0,1.0)).r*2.0-1.0; return abs(projection.y/(z+projection.x));}\n"
      "void main(){vec2 uv=gl_TexCoord[0].xy; float d=dist(uv); vec4 base=texture2D(scene,uv);"
      "float coc=smoothstep(focusStart,focusStart+160.0,d)*params.z; vec2 px=vec2(1.0/params.x,1.0/params.y);"
      "vec3 sum=base.rgb; float w=1.0;"
      "for(int i=0;i<16;i++){float a=float(i)*2.399963; float r=sqrt((float(i)+0.5)/16.0)*7.0*coc;"
      "vec2 p=uv+vec2(cos(a),sin(a))*px*r; float td=dist(p);"
      "float weight=smoothstep(d-35.0,d-5.0,td); sum+=texture2D(scene,clamp(p,0.0,1.0)).rgb*weight; w+=weight;}"
      "gl_FragColor=vec4(mix(base.rgb,sum/w,coc),base.a);}\n";
    typedef void (APIENTRY *voidfn)(void);
    typedef void (APIENTRY *enumfn)(GLenum);
    typedef void (APIENTRY *texfn)(GLenum,GLuint);
    typedef void (APIENTRY *xyfn)(float,float);
    GLint old3=0,old4=0, old_program=0; DWORD now=GetTickCount(); float dt; int mode;
    if (!g_dof_last_time) g_dof_last_time=now;
    dt=(float)(now-g_dof_last_time)*0.001f; g_dof_last_time=now; if(dt>0.1f) dt=0.1f;
    mode=ReloadState();
    if(mode) g_dof_focus_start=(mode==2)?160.0f:80.0f;
    if(mode) { g_dof_strength += dt*5.0f; if(g_dof_strength>1) g_dof_strength=1; }
    else { g_dof_strength -= dt*5.0f; if(g_dof_strength<0) g_dof_strength=0; }
    if(g_dof_strength<=0 || !g_ssr_color || !g_ssr_depth || !qglCreateShader || !sys_qglActiveTexture) return;
    if(!g_dof_program) {
        GLuint v=qglCreateShader(GL_VERTEX_SHADER), f=qglCreateShader(GL_FRAGMENT_SHADER); GLint ok=0; char err[1024];
        qglShaderSource(v,1,&vs,NULL); qglCompileShader(v); qglGetShaderiv(v,GL_COMPILE_STATUS,&ok);
        if(!ok) { qglGetShaderInfoLog(v,sizeof(err),NULL,err); LogMsg("[DOF] vertex: %s\n",err); return; }
        qglShaderSource(f,1,&fs,NULL); qglCompileShader(f); qglGetShaderiv(f,GL_COMPILE_STATUS,&ok);
        if(!ok) { qglGetShaderInfoLog(f,sizeof(err),NULL,err); LogMsg("[DOF] fragment: %s\n",err); return; }
        g_dof_program=qglCreateProgram(); qglAttachShader(g_dof_program,v); qglAttachShader(g_dof_program,f); qglLinkProgram(g_dof_program);
        qglGetProgramiv(g_dof_program,GL_LINK_STATUS,&ok);
        if(!ok) { qglGetProgramInfoLog(g_dof_program,sizeof(err),NULL,err); LogMsg("[DOF] link: %s\n",err); g_dof_program=0; return; }
        LogMsg("[DOF] Reload depth of field enabled\n");
    }
    ((void (APIENTRY *)(GLenum,GLint*))sys_glGetIntegerv)(0x8B8D,&old_program);
    ((void (APIENTRY *)(unsigned int))sys_glPushAttrib)(0x000FFFFF);
    sys_qglActiveTexture(GL_TEXTURE3); ((void (APIENTRY *)(GLenum,GLint*))sys_glGetIntegerv)(0x8069,&old3); ((texfn)sys_glBindTexture)(GL_TEXTURE_2D,g_ssr_color);
    sys_qglActiveTexture(GL_TEXTURE4); ((void (APIENTRY *)(GLenum,GLint*))sys_glGetIntegerv)(0x8069,&old4); ((texfn)sys_glBindTexture)(GL_TEXTURE_2D,g_ssr_depth);
    ((void (APIENTRY *)(GLint,GLint,GLsizei,GLsizei))sys_glViewport)(g_ssr_world_vp[0],g_ssr_world_vp[1],g_ssr_width,g_ssr_height);
    ((enumfn)sys_glDisable)(0x0B71); ((enumfn)sys_glDisable)(0x0BE2); ((enumfn)sys_glDisable)(0x0BC0); ((enumfn)sys_glDisable)(0x0B44); ((enumfn)sys_glDisable)(0x0C11);
    qglUseProgram(g_dof_program);
    qglUniform1i(qglGetUniformLocation(g_dof_program,"scene"),3); qglUniform1i(qglGetUniformLocation(g_dof_program,"dep"),4);
    qglUniform3f(qglGetUniformLocation(g_dof_program,"params"),(float)g_ssr_width,(float)g_ssr_height,g_dof_strength);
    qglUniform3f(qglGetUniformLocation(g_dof_program,"projection"),g_ssr_proj[10],g_ssr_proj[14],0);
    qglUniform1f(qglGetUniformLocation(g_dof_program,"focusStart"),g_dof_focus_start);
    ((enumfn)sys_glBegin)(GL_QUADS);
    ((xyfn)sys_glTexCoord2f)(0,0); ((xyfn)sys_glVertex2f)(-1,-1);
    ((xyfn)sys_glTexCoord2f)(1,0); ((xyfn)sys_glVertex2f)(1,-1);
    ((xyfn)sys_glTexCoord2f)(1,1); ((xyfn)sys_glVertex2f)(1,1);
    ((xyfn)sys_glTexCoord2f)(0,1); ((xyfn)sys_glVertex2f)(-1,1);
    ((voidfn)sys_glEnd)(); qglUseProgram((GLuint)old_program);
    sys_qglActiveTexture(GL_TEXTURE3); ((texfn)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)old3);
    sys_qglActiveTexture(GL_TEXTURE4); ((texfn)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)old4);
    sys_qglActiveTexture(g_active_unit); ((voidfn)sys_glPopAttrib)();
}

/* ADS depth of field: the muzzle stays sharp, weapon parts closer to the
   camera blur gradually. Works on its own copy of the finished frame so it
   can run after reload DOF / atmosphere without touching SSR history. */
static float g_weapon_depth_far;
static int g_ads_nocapture_frames = 0, g_ads_weapon_prepared_frames = 0;
static int ADSDebug(void) { char v[8]; return GetEnvironmentVariableA("ARKA_ADS_DEBUG", v, sizeof(v)) && v[0] == '1'; }
static GLuint g_ads_program = 0, g_ads_color = 0;
static int g_ads_tex_w = 0, g_ads_tex_h = 0;
static float g_ads_strength = 0.0f;
static DWORD g_ads_last_time = 0;
static float ADSTarget(void) {
    char test[8]; HMODULE h; typedef int (*ads_fn)(void); ads_fn fn; int v;
    if (GetEnvironmentVariableA("ARKA_ADS_DOF", test, sizeof(test)) && test[0] == '0') return 0.0f;
    if (GetEnvironmentVariableA("ARKA_ADS_DOF_TEST", test, sizeof(test)) && test[0] == '1') return 1.0f;
    h = GetModuleHandleA("gamex86.dll");
    fn = h ? (ads_fn)GetProcAddress(h, "GetGameADSState") : NULL;
    if (!fn) return 0.0f;
    v = fn(); if (v <= 0) return 0.0f; if (v > 1000) v = 1000;
    return (float)v * 0.001f;
}
static void DrawADSDOF(void) {
    static const char *vs = "#version 120\nvoid main(){gl_Position=gl_Vertex; gl_TexCoord[0]=gl_MultiTexCoord0;}\n";
    static const char *fs =
      "#version 120\nuniform sampler2D scene; uniform sampler2D dep; uniform vec3 params; uniform vec3 projection; uniform float dbg;\n"
      "float wdist(vec2 uv){float d=texture2D(dep,clamp(uv,0.0,1.0)).r; if(d>=projection.z*0.999) return -1.0;"
      "float z=(d/projection.z)*2.0-1.0; return abs(projection.y/(z+projection.x));}\n"
      "float wcoc(float wd,float focus){return wd>0.0 ? 1.0-smoothstep(focus*0.45,focus*0.92,wd) : 0.0;}\n"
      "void main(){vec2 uv=gl_TexCoord[0].xy; vec4 base=texture2D(scene,uv); float focus=-1.0;"
      "for(int y=0;y<5;y++) for(int x=0;x<5;x++) focus=max(focus,wdist(vec2(0.38+0.06*float(x),0.30+0.06*float(y))));"
      "if(focus<=0.0){gl_FragColor=(dbg>0.5)?vec4(mix(base.rgb,vec3(0.0,0.0,1.0),0.35),base.a):base;return;}"
      "float wd=wdist(uv); float c0=wcoc(wd,focus); float R=7.0*params.y/720.0; vec2 px=vec2(1.0/params.x,1.0/params.y);"
      "vec3 sum=base.rgb; float w=1.0;"
      "for(int i=0;i<24;i++){float a=float(i)*2.399963; float r=sqrt((float(i)+0.5)/24.0)*R;"
      "vec2 p=uv+vec2(cos(a),sin(a))*px*r; float sd=wdist(p); float cs=wcoc(sd,focus);"
      "float reach=(sd>0.0 ? max(cs,c0) : c0*0.6)*R;"
      "float wt=step(0.01,reach)*clamp(reach-r+1.0,0.0,1.0);"
      "sum+=texture2D(scene,clamp(p,0.0,1.0)).rgb*wt; w+=wt;}"
      "vec3 outc=mix(base.rgb,sum/w,params.z); if(dbg>0.5 && wd>0.0) outc=mix(outc,vec3(c0,1.0-c0,0.0),0.45);"
      "gl_FragColor=vec4(outc,base.a);}\n";
    typedef void (APIENTRY *voidfn)(void);
    typedef void (APIENTRY *enumfn)(GLenum);
    typedef void (APIENTRY *texfn)(GLenum,GLuint);
    typedef void (APIENTRY *xyfn)(float,float);
    typedef void (APIENTRY *getint_t)(GLenum, GLint*);
    typedef void (APIENTRY *param_t)(GLenum, GLenum, GLint);
    typedef void (APIENTRY *copy_t)(GLenum, GLint, GLenum, GLint, GLint, GLsizei, GLsizei, GLint);
    typedef void (APIENTRY *subcopy_t)(GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei);
    GLint old3=0, old4=0, old_program=0; DWORD now=GetTickCount(); float dt, target; int w, h;
    if (!g_ads_last_time) g_ads_last_time=now;
    dt=(float)(now-g_ads_last_time)*0.001f; g_ads_last_time=now; if(dt>0.1f) dt=0.1f;
    target=ADSTarget();
    if (ADSDebug()) {
        static DWORD last_log=0;
        if (now-last_log>1000) {
            /* Depth is still the captured world depth here (passes above disable depth test). */
            float z[25]; int i, hits=0; float maxd=-1.0f;
            for (i=0;i<25;i++) {
                int gx=g_ssr_world_vp[0]+(int)((0.38f+0.06f*(float)(i%5))*(float)g_ssr_width);
                int gy=g_ssr_world_vp[1]+(int)((0.30f+0.06f*(float)(i/5))*(float)g_ssr_height);
                z[i]=1.0f; ((void (APIENTRY *)(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*))sys_glReadPixels)(gx,gy,1,1,0x1902,0x1406,&z[i]);
                if (z[i] < g_weapon_depth_far*0.999f) {
                    float nz=(z[i]/g_weapon_depth_far)*2.0f-1.0f, dd=fabsf(g_ssr_proj[14]/(nz+g_ssr_proj[10]));
                    hits++; if (dd>maxd) maxd=dd;
                }
            }
            LogMsg("[ADS DEBUG] target=%.2f strength=%.2f weaponRange=%.3f gridHits=%d focus=%.1f nocapture=%d weaponPrepared=%d centerDepth=%.4f\n",
                target, g_ads_strength, g_weapon_depth_far, hits, maxd, g_ads_nocapture_frames, g_ads_weapon_prepared_frames, z[12]);
            g_ads_nocapture_frames=0; g_ads_weapon_prepared_frames=0; last_log=now;
        }
    }
    if (g_ads_strength < target) { g_ads_strength += dt*6.0f; if (g_ads_strength > target) g_ads_strength = target; }
    else if (g_ads_strength > target) { g_ads_strength -= dt*7.0f; if (g_ads_strength < target) g_ads_strength = target; }
    if (g_ads_strength<=0.001f || !g_ssr_depth || !qglCreateShader || !sys_qglActiveTexture) return;
    w=g_ssr_width; h=g_ssr_height; if (w<=0 || h<=0) return;
    if (!g_ads_program) {
        GLuint v=qglCreateShader(GL_VERTEX_SHADER), f=qglCreateShader(GL_FRAGMENT_SHADER); GLint ok=0; char err[1024];
        static int failed=0; if (failed) return;
        qglShaderSource(v,1,&vs,NULL); qglCompileShader(v); qglGetShaderiv(v,GL_COMPILE_STATUS,&ok);
        if(!ok) { qglGetShaderInfoLog(v,sizeof(err),NULL,err); LogMsg("[ADS DOF] vertex: %s\n",err); failed=1; return; }
        qglShaderSource(f,1,&fs,NULL); qglCompileShader(f); qglGetShaderiv(f,GL_COMPILE_STATUS,&ok);
        if(!ok) { qglGetShaderInfoLog(f,sizeof(err),NULL,err); LogMsg("[ADS DOF] fragment: %s\n",err); failed=1; return; }
        g_ads_program=qglCreateProgram(); qglAttachShader(g_ads_program,v); qglAttachShader(g_ads_program,f); qglLinkProgram(g_ads_program);
        qglGetProgramiv(g_ads_program,GL_LINK_STATUS,&ok);
        if(!ok) { qglGetProgramInfoLog(g_ads_program,sizeof(err),NULL,err); LogMsg("[ADS DOF] link: %s\n",err); g_ads_program=0; failed=1; return; }
        LogMsg("[ADS DOF] Weapon depth of field enabled\n");
    }
    ((getint_t)sys_glGetIntegerv)(0x8B8D,&old_program);
    ((void (APIENTRY *)(unsigned int))sys_glPushAttrib)(0x000FFFFF);
    /* Copy the finished world frame (after reload DOF / atmosphere). */
    sys_qglActiveTexture(GL_TEXTURE3); ((getint_t)sys_glGetIntegerv)(0x8069,&old3);
    if (!g_ads_color) ((void (APIENTRY *)(GLsizei,GLuint*))sys_glGenTextures)(1,&g_ads_color);
    ((texfn)sys_glBindTexture)(GL_TEXTURE_2D,g_ads_color);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
    if (g_ads_tex_w!=w || g_ads_tex_h!=h) { ((copy_t)sys_glCopyTexImage2D)(GL_TEXTURE_2D,0,GL_RGBA,g_ssr_world_vp[0],g_ssr_world_vp[1],w,h,0); g_ads_tex_w=w; g_ads_tex_h=h; }
    else ((subcopy_t)sys_glCopyTexSubImage2D)(GL_TEXTURE_2D,0,0,0,g_ssr_world_vp[0],g_ssr_world_vp[1],w,h);
    sys_qglActiveTexture(GL_TEXTURE4); ((getint_t)sys_glGetIntegerv)(0x8069,&old4); ((texfn)sys_glBindTexture)(GL_TEXTURE_2D,g_ssr_depth);
    ((void (APIENTRY *)(GLint,GLint,GLsizei,GLsizei))sys_glViewport)(g_ssr_world_vp[0],g_ssr_world_vp[1],w,h);
    ((enumfn)sys_glDisable)(0x0B71); ((enumfn)sys_glDisable)(0x0BE2); ((enumfn)sys_glDisable)(0x0BC0); ((enumfn)sys_glDisable)(0x0B44); ((enumfn)sys_glDisable)(0x0C11);
    qglUseProgram(g_ads_program);
    qglUniform1i(qglGetUniformLocation(g_ads_program,"scene"),3); qglUniform1i(qglGetUniformLocation(g_ads_program,"dep"),4);
    qglUniform3f(qglGetUniformLocation(g_ads_program,"params"),(float)w,(float)h,g_ads_strength);
    qglUniform3f(qglGetUniformLocation(g_ads_program,"projection"),g_ssr_proj[10],g_ssr_proj[14],g_weapon_depth_far);
    qglUniform1f(qglGetUniformLocation(g_ads_program,"dbg"),ADSDebug()?1.0f:0.0f);
    ((enumfn)sys_glBegin)(GL_QUADS);
    ((xyfn)sys_glTexCoord2f)(0,0); ((xyfn)sys_glVertex2f)(-1,-1);
    ((xyfn)sys_glTexCoord2f)(1,0); ((xyfn)sys_glVertex2f)(1,-1);
    ((xyfn)sys_glTexCoord2f)(1,1); ((xyfn)sys_glVertex2f)(1,1);
    ((xyfn)sys_glTexCoord2f)(0,1); ((xyfn)sys_glVertex2f)(-1,1);
    ((voidfn)sys_glEnd)(); qglUseProgram((GLuint)old_program);
    sys_qglActiveTexture(GL_TEXTURE3); ((texfn)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)old3);
    sys_qglActiveTexture(GL_TEXTURE4); ((texfn)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)old4);
    sys_qglActiveTexture(g_active_unit); ((voidfn)sys_glPopAttrib)();
}

static void PatchRefGL(void) {
    static int patched = 0;
    if (patched) return;
    HMODULE mod = GetModuleHandleA("ref_gl.dll");
    if (!mod) return;

    /* 1. Eliminate 1999 CPU lightmap corner cutoff at 0x5800 */
    unsigned char *target = (unsigned char*)mod + 0x5800;
    if (target[0] == 0xa1 && target[1] == 0x38 && target[2] == 0xca && target[3] == 0x06 && target[4] == 0x10) {
        DWORD oldProt;
        if (VirtualProtect(target, 16, PAGE_EXECUTE_READWRITE, &oldProt)) {
            // jmp to 0x1000587a (relative jump +0x78)
            target[0] = 0xeb;
            target[1] = 0x78;
            VirtualProtect(target, 16, oldProt, &oldProt);
            LogMsg("[LIGHTING] Successfully patched ref_gl R_AddDynamicLights to eliminate 1999 CPU lightmap corner cutoffs!\n");
        }
    }

    /* 2. Suppress legacy 1999 black polygon disc at 0x13324 and 0x1462E */
    unsigned char *sh1 = (unsigned char*)mod + 0x13324;
    if (sh1[0] == 0x74 && sh1[1] == 0x64) {
        DWORD oldProt;
        if (VirtualProtect(sh1, 8, PAGE_EXECUTE_READWRITE, &oldProt)) {
            sh1[0] = 0xeb; /* unconditional jump over 1999 black disc */
            VirtualProtect(sh1, 8, oldProt, &oldProt);
            LogMsg("[LIGHTING] Suppressed legacy 1999 black polygon shadow disc #1\n");
        }
    }
    unsigned char *sh2 = (unsigned char*)mod + 0x1462E;
    if (sh2[0] == 0x75 && sh2[1] == 0x07) {
        DWORD oldProt;
        if (VirtualProtect(sh2, 8, PAGE_EXECUTE_READWRITE, &oldProt)) {
            sh2[0] = 0xeb; /* unconditional jump over 1999 black disc */
            VirtualProtect(sh2, 8, oldProt, &oldProt);
            LogMsg("[LIGHTING] Suppressed legacy 1999 black polygon shadow disc #2\n");
        }
    }

    /* Keep the renderer's projected model shadows when the menu disables
       screen-space effects. The signatures gate this exact renderer build. */
    {
        unsigned char *gate=(unsigned char*)mod+0xa139;
        unsigned char *quality=(unsigned char*)mod+0xa15e;
        static const unsigned char expected_gate[]={0x0f,0x85,0x0c,0x01,0x00,0x00};
        static const unsigned char expected_quality[]={0x74,0x47};
        static const unsigned char expected_compare[]={0x81,0x79,0x14,0x00,0x00,0x80,0x3f};
        DWORD old1,old2;
        IMAGE_DOS_HEADER *dos=(IMAGE_DOS_HEADER*)mod;
        IMAGE_NT_HEADERS *nt=NULL;
        if(dos->e_magic==IMAGE_DOS_SIGNATURE && dos->e_lfanew>0 && dos->e_lfanew<0x1000)
            nt=(IMAGE_NT_HEADERS*)((unsigned char*)mod+dos->e_lfanew);
        if (nt && nt->Signature==IMAGE_NT_SIGNATURE && nt->FileHeader.TimeDateStamp==0x37d33d9d && nt->OptionalHeader.SizeOfImage==0x133000 &&
            !memcmp(gate,expected_gate,sizeof(expected_gate)) &&
            !memcmp(quality,expected_quality,sizeof(expected_quality)) &&
            !memcmp((unsigned char*)mod+0xa157,expected_compare,sizeof(expected_compare)) &&
            VirtualProtect(gate,sizeof(expected_gate),PAGE_EXECUTE_READWRITE,&old1)) {
            if(VirtualProtect(quality,sizeof(expected_quality),PAGE_EXECUTE_READWRITE,&old2)) {
                memset(gate,0x90,sizeof(expected_gate)); quality[0]=0xeb;
                FlushInstructionCache(GetCurrentProcess(),gate,sizeof(expected_gate));
                FlushInstructionCache(GetCurrentProcess(),quality,sizeof(expected_quality));
                VirtualProtect(quality,sizeof(expected_quality),old2,&old2);
                LogMsg("[MODEL SHADOW] Native projected shadows enabled in both modes\n");
            }
            VirtualProtect(gate,sizeof(expected_gate),old1,&old1);
        }
    }
    patched = 1;
}

#define PatchRefGLDynamicLights PatchRefGL

static int SSREnabled(void) {
    static int s_gpu_supported = -1;
    static int s_last_state = -1;
    int current_state = 1;

    if (s_gpu_supported < 0) {
        GLint units = 0;
        typedef void (APIENTRY *getint_t)(GLenum, GLint*);
        ((getint_t)sys_glGetIntegerv)(0x8872, &units); /* fragment texture units */
        s_gpu_supported = (units >= 5 && sys_qglActiveTexture && qglUniformMatrix4fv) ? 1 : 0;
        LogMsg("[RAYTRACING] GPU capability: %s (fragment texture units: %d)\n", s_gpu_supported ? "SUPPORTED" : "UNSUPPORTED", units);
    }
    if (!s_gpu_supported) return 0;

    /* Check in-game graphics menu cvar (gl_shadows / raytrace) */
    HMODULE hRef = GetModuleHandleA("ref_gl.dll");
    if (hRef) {
        void **ppCvar = (void**)((uintptr_t)hRef + 0x6CBEC);
        if (ppCvar && *ppCvar) {
            char *cvar = (char*)(*ppCvar);
            float val = *(float*)(cvar + 0x14);
            char *str = *(char**)(cvar + 0x4);
            current_state = (val > 0.0f || (str && str[0] == '1')) ? 1 : 0;
        }
    } else {
        char opt[8];
        if (GetEnvironmentVariableA("ARKA_SSR", opt, sizeof(opt)) && opt[0] == '0')
            current_state = 0;
    }

    if (current_state != s_last_state) {
        /* Never reuse a frame captured before a mode change. */
        g_ssr_history = 0;
        g_ssr_frame_world = 0;
        LogMsg("[RAYTRACING] In-game menu state changed: %s\n", current_state ? "ENABLED (Ray-traced SSR + Contact Shadows ON)" : "DISABLED (Fast Rasterization)");
        s_last_state = current_state;
    }

    return current_state;
}

/* Invert the captured projection for previous-frame reprojection. */
static int InvertProjection(const float *m, float *out) {
    double a[4][8]; int r,c,k,pivot;
    for(r=0;r<4;r++) for(c=0;c<8;c++) a[r][c]=c<4 ? m[c*4+r] : (c-4==r ? 1.0 : 0.0);
    for(c=0;c<4;c++) {
        pivot=c; for(r=c+1;r<4;r++) if(fabs(a[r][c])>fabs(a[pivot][c])) pivot=r;
        if(fabs(a[pivot][c])<1e-10) return 0;
        if(pivot!=c) for(k=0;k<8;k++){double t=a[c][k];a[c][k]=a[pivot][k];a[pivot][k]=t;}
        {double d=a[c][c];for(k=0;k<8;k++)a[c][k]/=d;}
        for(r=0;r<4;r++) if(r!=c){double d=a[r][c];for(k=0;k<8;k++)a[r][k]-=d*a[c][k];}
    }
    for(r=0;r<4;r++) for(c=0;c<4;c++) out[c*4+r]=(float)a[r][c+4];
    return 1;
}

static void SSRPrepareWorld(void) {
    typedef void (APIENTRY *getfloat_t)(GLenum, GLfloat*);
    if (g_ssr_frame_world) return;
    ((getfloat_t)sys_glGetFloatv)(0x0BA6, g_ssr_view);
    ((getfloat_t)sys_glGetFloatv)(0x0BA7, g_ssr_proj);
    ((void (APIENTRY *)(GLenum,GLint*))sys_glGetIntegerv)(0x0BA2,g_ssr_world_vp);
    /* Invert the camera view, not the current brush model transform. */
    {
        int i,j; memset(g_ssr_inv_view,0,sizeof(g_ssr_inv_view));
        for(i=0;i<3;i++) for(j=0;j<3;j++) g_ssr_inv_view[i*4+j]=g_ssr_view[j*4+i];
        for(i=0;i<3;i++) g_ssr_inv_view[12+i]=-(g_ssr_inv_view[i]*g_ssr_view[12]+g_ssr_inv_view[4+i]*g_ssr_view[13]+g_ssr_inv_view[8+i]*g_ssr_view[14]);
        g_ssr_inv_view[15]=1.0f;
    }
    g_ssr_frame_world = 1;
    /* Projection changes and camera cuts invalidate reprojection. A new history
       is captured at swap; texture existence alone does not make it valid. */
    if (g_ssr_history) {
        float rotation_delta = 0.0f, projection_delta = 0.0f;
        float old_camera[3], new_camera[3], translation_delta = 0.0f;
        int i, j;
        for (i = 0; i < 16; ++i) {
            float d = fabsf(g_ssr_proj[i] - g_ssr_prev_proj[i]);
            if (d > projection_delta) projection_delta = d;
        }
        for (i = 0; i < 3; ++i) {
            old_camera[i] = new_camera[i] = 0.0f;
            for (j = 0; j < 3; ++j) {
                float d = g_ssr_view[i * 4 + j] - g_ssr_prev_view[i * 4 + j];
                rotation_delta += d * d;
                old_camera[i] -= g_ssr_prev_view[i * 4 + j] * g_ssr_prev_view[12 + j];
                new_camera[i] -= g_ssr_view[i * 4 + j] * g_ssr_view[12 + j];
            }
            translation_delta += (new_camera[i] - old_camera[i]) * (new_camera[i] - old_camera[i]);
        }
        if (projection_delta > 0.35f || rotation_delta > 0.08f || translation_delta > 576.0f ||
            memcmp(g_ssr_world_vp,g_ssr_prev_vp,sizeof(g_ssr_world_vp))!=0)
            g_ssr_history = 0;
    }
}

static void SSRCapture(void) {
    typedef void (APIENTRY *getint_t)(GLenum, GLint*);
    typedef void (APIENTRY *gen_t)(GLsizei, GLuint*);
    typedef void (APIENTRY *bind_t)(GLenum, GLuint);
    typedef void (APIENTRY *param_t)(GLenum, GLenum, GLint);
    typedef void (APIENTRY *copy_t)(GLenum, GLint, GLenum, GLint, GLint, GLsizei, GLsizei, GLint);
    typedef void (APIENTRY *subcopy_t)(GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei);
    GLint vp[4], old3=0, old4=0; int resize;
    if (!g_ssr_frame_world) { g_ssr_history=0; return; }
    /* The 2D transition can change GL_VIEWPORT before this capture. */
    memcpy(vp,g_ssr_world_vp,sizeof(vp));
    if(vp[2]<=0 || vp[3]<=0 || vp[2]>8192 || vp[3]>8192) { g_ssr_history=0; g_ssr_frame_world=0; return; }
    if(!g_ssr_color) { ((gen_t)sys_glGenTextures)(1,&g_ssr_color); ((gen_t)sys_glGenTextures)(1,&g_ssr_depth); }
    resize=(g_ssr_width!=vp[2] || g_ssr_height!=vp[3]);
    sys_qglActiveTexture(GL_TEXTURE3); ((getint_t)sys_glGetIntegerv)(0x8069,&old3);
    ((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,g_ssr_color);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
    if(resize) ((copy_t)sys_glCopyTexImage2D)(GL_TEXTURE_2D,0,GL_RGBA,vp[0],vp[1],vp[2],vp[3],0);
    else ((subcopy_t)sys_glCopyTexSubImage2D)(GL_TEXTURE_2D,0,0,0,vp[0],vp[1],vp[2],vp[3]);
    ((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)old3);
    sys_qglActiveTexture(GL_TEXTURE4); ((getint_t)sys_glGetIntegerv)(0x8069,&old4);
    ((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,g_ssr_depth);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,0x2600); /* nearest */
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,0x2600);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
    if(resize) ((copy_t)sys_glCopyTexImage2D)(GL_TEXTURE_2D,0,0x1902,vp[0],vp[1],vp[2],vp[3],0);
    else ((subcopy_t)sys_glCopyTexSubImage2D)(GL_TEXTURE_2D,0,0,0,vp[0],vp[1],vp[2],vp[3]);
    ((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)old4);
    sys_qglActiveTexture(g_active_unit);
    g_ssr_width=vp[2]; g_ssr_height=vp[3];
    memcpy(g_ssr_prev_view,g_ssr_view,sizeof(g_ssr_view));
    memcpy(g_ssr_prev_proj,g_ssr_proj,sizeof(g_ssr_proj));
    memcpy(g_ssr_prev_vp,g_ssr_world_vp,sizeof(g_ssr_world_vp));
    g_ssr_history=InvertProjection(g_ssr_prev_proj,g_ssr_prev_inv_proj); g_ssr_frame_world=0;
    g_ssr_captured_this_frame=1;
    if(resize) LogMsg("[SSR] Captured scene textures %dx%d\n",g_ssr_width,g_ssr_height);
}

#define WET_MAX_LIGHTS 2048
#define WET_SOURCE_LIGHTS 8
#define WET_ACTIVE_LIGHTS 16
typedef struct { float x,y,z,r,g,b,power; } wet_light_t;
static wet_light_t g_wet_lights[WET_MAX_LIGHTS];
static int g_wet_count = 0, g_wet_loaded = 0, g_wet_updated = 0;
static GLint g_wet_pos[WET_ACTIVE_LIGHTS], g_wet_color[WET_ACTIVE_LIGHTS], g_wet_radius[WET_ACTIVE_LIGHTS];
typedef struct { wet_light_t light; int id, active, wanted; float fade; } wet_transition_t;
static wet_transition_t g_wet_transition[WET_ACTIVE_LIGHTS];
/* Screen-space atmospheric scattering, limited by the captured world depth. */
static GLuint g_atmo_program=0;
static void DrawAtmosphere(void) {
    static const char *vs="#version 120\nvoid main(){gl_Position=gl_Vertex;gl_TexCoord[0]=gl_MultiTexCoord0;}\n";
    static const char *fs=
      "#version 120\nuniform sampler2D dep; uniform mat4 view; uniform mat4 proj; uniform vec3 lp[3]; uniform vec3 lc[3]; uniform float flash;\n"
      "float depthAt(vec2 uv){float z=texture2D(dep,clamp(uv,0.0,1.0)).r*2.0-1.0;return abs(proj[3][2]/(z+proj[2][2]));}\n"
      "void main(){vec2 uv=gl_TexCoord[0].xy;float d=depthAt(uv);vec3 glow=vec3(0.0);\n"
      "for(int j=0;j<3;j++){if(lc[j].r+lc[j].g+lc[j].b>0.001){vec4 v=view*vec4(lp[j],1.0);vec4 p=proj*v;if(p.w>1.0){vec2 q=p.xy/p.w*0.5+0.5;float z=-v.z;"
      "if(q.x>0.01&&q.x<0.99&&q.y>0.01&&q.y<0.99&&z>20.0){float visible=smoothstep(z-28.0,z-8.0,depthAt(q));vec2 delta=(q-uv)/12.0;vec2 sampleUV=uv;float sum=0.0;"
      "for(int i=0;i<12;i++){sampleUV+=delta;sum+=smoothstep(z-28.0,z+12.0,depthAt(sampleUV));}"
      "float fall=exp(-length((uv-q)*vec2(1.2,1.0))*3.5);float behind=smoothstep(z-32.0,z+24.0,d);glow+=lc[j]*visible*behind*fall*(sum/12.0)*0.035;}}}}\n"
      "vec2 xy=(uv*2.0-1.0)/vec2(proj[0][0],proj[1][1]);vec3 ray=normalize(vec3(xy,-1.0));float cone=smoothstep(0.88,0.985,dot(ray,normalize(vec3(-3.5,4.0,-449.0))));"
      "float travel=1.0-exp(-min(d,700.0)/260.0);glow+=vec3(1.0,0.97,0.90)*flash*cone*travel*0.045;gl_FragColor=vec4(glow,0.0);}\n";
    typedef void (APIENTRY *voidfn)(void); typedef void (APIENTRY *enumfn)(GLenum);
    typedef void (APIENTRY *texfn)(GLenum,GLuint); typedef void (APIENTRY *xyfn)(float,float);
    GLint old4=0,old_program=0; int i,n=0,flash=GetFlashlightState(); char env[8];
    if(GetEnvironmentVariableA("ARKA_ATMOSPHERE",env,sizeof(env)) && env[0]=='0') return;
    if(!g_ssr_history||!g_ssr_depth||!qglCreateShader||!qglUniformMatrix4fv||!sys_qglActiveTexture) return;
    if(!g_atmo_program){GLuint v=qglCreateShader(GL_VERTEX_SHADER),f=qglCreateShader(GL_FRAGMENT_SHADER);GLint ok=0;char err[1024];
      qglShaderSource(v,1,&vs,NULL);qglCompileShader(v);qglGetShaderiv(v,GL_COMPILE_STATUS,&ok);if(!ok){qglGetShaderInfoLog(v,sizeof(err),NULL,err);LogMsg("[ATMO] vertex: %s\n",err);return;}
      qglShaderSource(f,1,&fs,NULL);qglCompileShader(f);qglGetShaderiv(f,GL_COMPILE_STATUS,&ok);if(!ok){qglGetShaderInfoLog(f,sizeof(err),NULL,err);LogMsg("[ATMO] fragment: %s\n",err);return;}
      g_atmo_program=qglCreateProgram();qglAttachShader(g_atmo_program,v);qglAttachShader(g_atmo_program,f);qglLinkProgram(g_atmo_program);qglGetProgramiv(g_atmo_program,GL_LINK_STATUS,&ok);
      if(!ok){qglGetProgramInfoLog(g_atmo_program,sizeof(err),NULL,err);LogMsg("[ATMO] link: %s\n",err);g_atmo_program=0;return;}LogMsg("[ATMO] Depth-aware light shafts enabled\n");}
    ((void (APIENTRY *)(GLenum,GLint*))sys_glGetIntegerv)(0x8B8D,&old_program);((void (APIENTRY *)(unsigned int))sys_glPushAttrib)(0x000FFFFF);
    sys_qglActiveTexture(GL_TEXTURE4);((void (APIENTRY *)(GLenum,GLint*))sys_glGetIntegerv)(0x8069,&old4);((texfn)sys_glBindTexture)(GL_TEXTURE_2D,g_ssr_depth);
    ((void (APIENTRY *)(GLint,GLint,GLsizei,GLsizei))sys_glViewport)(g_ssr_world_vp[0],g_ssr_world_vp[1],g_ssr_width,g_ssr_height);
    ((enumfn)sys_glDisable)(0x0B71);((enumfn)sys_glDisable)(0x0BC0);((enumfn)sys_glDisable)(0x0B44);((enumfn)sys_glDisable)(0x0C11);
    ((enumfn)sys_glEnable)(0x0BE2);((void (APIENTRY *)(GLenum,GLenum))sys_glBlendFunc)(1,1);qglUseProgram(g_atmo_program);
    qglUniform1i(qglGetUniformLocation(g_atmo_program,"dep"),4);qglUniform1f(qglGetUniformLocation(g_atmo_program,"flash"),(float)flash);
    qglUniformMatrix4fv(qglGetUniformLocation(g_atmo_program,"view"),1,0,g_ssr_view);qglUniformMatrix4fv(qglGetUniformLocation(g_atmo_program,"proj"),1,0,g_ssr_proj);
    for(i=0;i<WET_ACTIVE_LIGHTS&&n<3;i++){wet_transition_t *t=&g_wet_transition[i];float *m=g_ssr_view;float x=t->light.x,y=t->light.y,z=t->light.z;
      float vx=m[0]*x+m[4]*y+m[8]*z+m[12],vy=m[1]*x+m[5]*y+m[9]*z+m[13],vz=m[2]*x+m[6]*y+m[10]*z+m[14];char name[16];float k;
      if(!t->active||t->id<=0||t->fade<0.01f||vz>=-20.0f)continue;
      if(fabsf(vx*g_ssr_proj[0]/vz)>0.98f||fabsf(vy*g_ssr_proj[5]/vz)>0.98f)continue;
      k=t->fade; if(k>1)k=1; sprintf(name,"lp[%d]",n);qglUniform3f(qglGetUniformLocation(g_atmo_program,name),x,y,z);
      sprintf(name,"lc[%d]",n);qglUniform3f(qglGetUniformLocation(g_atmo_program,name),t->light.r*k,t->light.g*k,t->light.b*k);n++;}
    for(;n<3;n++){char name[16];sprintf(name,"lc[%d]",n);qglUniform3f(qglGetUniformLocation(g_atmo_program,name),0,0,0);}
    ((enumfn)sys_glBegin)(GL_QUADS);((xyfn)sys_glTexCoord2f)(0,0);((xyfn)sys_glVertex2f)(-1,-1);((xyfn)sys_glTexCoord2f)(1,0);((xyfn)sys_glVertex2f)(1,-1);
    ((xyfn)sys_glTexCoord2f)(1,1);((xyfn)sys_glVertex2f)(1,1);((xyfn)sys_glTexCoord2f)(0,1);((xyfn)sys_glVertex2f)(-1,1);((voidfn)sys_glEnd)();
    qglUseProgram((GLuint)old_program);sys_qglActiveTexture(GL_TEXTURE4);((texfn)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)old4);sys_qglActiveTexture(g_active_unit);((voidfn)sys_glPopAttrib)();
}
static DWORD g_wet_transition_time;
static int g_wet_transition_started;
static void ResetWetTransitions(void) {
    memset(g_wet_transition, 0, sizeof(g_wet_transition));
    g_wet_transition_time = 0;
    g_wet_transition_started = 0;
}

/* The original ref_gl build exposes its current BSP name in its model table.
   The timestamp and image size gate this layout; other renderers get no map lights. */
static int CurrentWetMap(char *name, size_t size) {
    HMODULE mod=GetModuleHandleA("ref_gl.dll");
    IMAGE_DOS_HEADER *dos; IMAGE_NT_HEADERS *nt; const char *raw; size_t i=0;
    if(!mod || size<8) return 0;
    dos=(IMAGE_DOS_HEADER*)mod;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<=0 || dos->e_lfanew>0x1000) return 0;
    nt=(IMAGE_NT_HEADERS*)((unsigned char*)mod+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->FileHeader.TimeDateStamp!=0x37d33d9d || nt->OptionalHeader.SizeOfImage!=0x133000) return 0;
    raw=(const char*)mod+0x6d040;
    if(strncmp(raw,"maps/",5)!=0) return 0;
    raw+=5;
    while(i+1<size && i<50 && raw[i] && raw[i]!='.') {
        unsigned char c=(unsigned char)raw[i];
        if(!isalnum(c) && c!='_' && c!='-') return 0;
        name[i]=(char)tolower(c); i++;
    }
    if(!i || strncmp(raw+i,".bsp",4)!=0 || raw[i+4]!=0) return 0;
    name[i]=0; return 1;
}
/* Proje verileri (hires normal haritalari, wetlights, wetnorm) mod klasorunde durur.
   Komut satirindaki "+set game X" okunur; "main/..." yollari once "X/..." olarak denenir,
   dosya orada yoksa eskisi gibi "main/..." kullanilir. */
static char g_data_gamedir[64];
static int g_data_gamedir_init=0;
static const char *DataGameDir(void) {
    if(!g_data_gamedir_init) {
        /* GetCommandLineA tamponu motor tarafindan ayristirilirken bolunur; W kopyasi saglam kalir. */
        static char cmd[4096]; const char *c=cmd, *p;
        cmd[0]=0;
        WideCharToMultiByte(CP_ACP,0,GetCommandLineW(),-1,cmd,sizeof(cmd),NULL,NULL);
        cmd[sizeof(cmd)-1]=0;
        g_data_gamedir_init=1; g_data_gamedir[0]=0;
        for(p=c; c && *p; p++) {
            if(!_strnicmp(p,"+set",4) && (p[4]==' '||p[4]=='\t')) {
                const char *q=p+4; size_t j=0;
                while(*q==' '||*q=='\t') q++;
                if(_strnicmp(q,"game",4) || (q[4]!=' '&&q[4]!='\t')) continue;
                q+=4; while(*q==' '||*q=='\t') q++;
                if(*q=='"') q++;
                while(q[j] && (isalnum((unsigned char)q[j])||q[j]=='_'||q[j]=='-') && j+1<sizeof(g_data_gamedir)) { g_data_gamedir[j]=q[j]; j++; }
                g_data_gamedir[j]=0;
            }
        }
        LogMsg("[DATA DIR] game='%s'\n", g_data_gamedir);
    }
    return g_data_gamedir;
}
static void ResolveDataPath(const char *in, char *out, size_t n) {
    const char *g=DataGameDir();
    if(!_strnicmp(in,"main/",5) && g[0] && _stricmp(g,"main")) {
        snprintf(out,n,"%s/%s",g,in+5);
        if(GetFileAttributesA(out)!=INVALID_FILE_ATTRIBUTES) return;
    }
    snprintf(out,n,"%s",in);
}

/* ---- PAK okuyucu --------------------------------------------------------------
   Dagitim surumunde veriler (wetlights, wetnorm, *_norm.png) mod klasorundeki
   pak1.pak ... pak9.pak (Quake II PACK bicimi) icindedir. Once duz dosyaya bakilir
   (gelistirme duzeni), bulunamazsa PAK'lara bakilir. En yuksek numarali PAK once. */
typedef struct { char name[57]; int off, len; } kpak_ent_t;
typedef struct { char file[MAX_PATH]; kpak_ent_t *e; int n; } kpak_t;
static kpak_t g_kpak[10];
static int g_kpak_init=0;
static void KpakInit(void) {
    int i;
    if(g_kpak_init) return; g_kpak_init=1;
    if(!DataGameDir()[0]) return;
    for(i=9;i>=0;i--) {
        char file[MAX_PATH]; HANDLE h; DWORD got; int hdr[3]; unsigned char *dir; int j, n;
        snprintf(file,sizeof(file),"%s/pak%d.pak",DataGameDir(),i);
        h=CreateFileA(file,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
        if(h==INVALID_HANDLE_VALUE) continue;
        if(!ReadFile(h,hdr,12,&got,NULL) || got!=12 || memcmp(hdr,"PACK",4) || hdr[2]<=0 || hdr[2]%64 || hdr[2]>64*65536) { CloseHandle(h); continue; }
        n=hdr[2]/64; dir=(unsigned char*)malloc(hdr[2]);
        if(!dir || SetFilePointer(h,hdr[1],NULL,FILE_BEGIN)==INVALID_SET_FILE_POINTER || !ReadFile(h,dir,hdr[2],&got,NULL) || got!=(DWORD)hdr[2]) { free(dir); CloseHandle(h); continue; }
        CloseHandle(h);
        g_kpak[i].e=(kpak_ent_t*)calloc(n,sizeof(kpak_ent_t));
        if(!g_kpak[i].e) { free(dir); continue; }
        for(j=0;j<n;j++) {
            memcpy(g_kpak[i].e[j].name,dir+j*64,56); g_kpak[i].e[j].name[56]=0;
            memcpy(&g_kpak[i].e[j].off,dir+j*64+56,4); memcpy(&g_kpak[i].e[j].len,dir+j*64+60,4);
        }
        free(dir); g_kpak[i].n=n; strcpy(g_kpak[i].file,file);
        LogMsg("[PAK] %s: %d entries\n",file,n);
    }
}
static const char *KpakRel(const char *in) { return !_strnicmp(in,"main/",5) ? in+5 : in; }
static const kpak_ent_t *KpakFind(const char *rel, int *pak) {
    int i, j; KpakInit();
    for(i=9;i>=0;i--) for(j=0;j<g_kpak[i].n;j++)
        if(!_stricmp(g_kpak[i].e[j].name,rel)) { if(pak) *pak=i; return &g_kpak[i].e[j]; }
    return NULL;
}
/* Dosyayi bellege okur (sonuna NUL eklenir); free() ile birakilir. */
static unsigned char *KpakRead(const char *rel, DWORD *outlen) {
    int pak=0; const kpak_ent_t *e=KpakFind(rel,&pak); HANDLE h; unsigned char *buf; DWORD got;
    if(!e || e->len<0) return NULL;
    h=CreateFileA(g_kpak[pak].file,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE) return NULL;
    buf=(unsigned char*)malloc((size_t)e->len+1);
    if(!buf || SetFilePointer(h,e->off,NULL,FILE_BEGIN)==INVALID_SET_FILE_POINTER || !ReadFile(h,buf,(DWORD)e->len,&got,NULL) || got!=(DWORD)e->len) { free(buf); CloseHandle(h); return NULL; }
    CloseHandle(h); buf[e->len]=0; if(outlen) *outlen=(DWORD)e->len; return buf;
}
/* "main/..." bicimindeki bir veri yolu duz dosya olarak ya da PAK icinde var mi? */
static int DataExists(const char *main_rel) {
    char p[MAX_PATH]; ResolveDataPath(main_rel,p,sizeof(p));
    if(GetFileAttributesA(p)!=INVALID_FILE_ATTRIBUTES) return 1;
    return KpakFind(KpakRel(main_rel),NULL)!=NULL;
}

static char g_wet_map[64];
static void LoadWetLights(void) {
    char path[MAX_PATH], map[64]; FILE *f; wet_light_t v; DWORD override;
    if(!CurrentWetMap(map,sizeof(map))) return;
    if(strcmp(map,g_wet_map)!=0) {
        strcpy(g_wet_map,map); g_wet_count=0; g_wet_loaded=0; g_ssr_history=0; ResetWetTransitions();
    }
    if (g_wet_loaded) return;
    g_wet_loaded=1;
    override=GetEnvironmentVariableA("ARKA_WET_LIGHTS",path,sizeof(path));
    if(!override) { char rel[MAX_PATH]; snprintf(rel,sizeof(rel),"main/wetlights/%s.txt",map); ResolveDataPath(rel,path,sizeof(path)); }
    else if(override>=sizeof(path)) return;
    f=fopen(path,"r");
    if(!f && !override) {
        char rel[MAX_PATH]; DWORD len=0; unsigned char *buf; snprintf(rel,sizeof(rel),"wetlights/%s.txt",map);
        buf=KpakRead(rel,&len);
        if(buf) {
            const char *p=(const char*)buf; int used=0;
            while(g_wet_count<WET_MAX_LIGHTS && sscanf(p,"%f %f %f %f %f %f %f%n",&v.x,&v.y,&v.z,&v.r,&v.g,&v.b,&v.power,&used)==7) {
                p+=used;
                if(v.power>0 && v.power<=1000 && v.r>=0 && v.r<=8 && v.g>=0 && v.g<=8 && v.b>=0 && v.b<=8)
                    g_wet_lights[g_wet_count++]=v;
            }
            free(buf);
            LogMsg("[WET LIGHTS] Map %s: loaded %d from pak %s\n",map,g_wet_count,rel);
            return;
        }
    }
    if(!f) { LogMsg("[WET LIGHTS] No static light data for %s\n",map); return; }
    while(g_wet_count<WET_MAX_LIGHTS && fscanf(f,"%f %f %f %f %f %f %f",&v.x,&v.y,&v.z,&v.r,&v.g,&v.b,&v.power)==7) {
        if(v.power>0 && v.power<=1000 && v.r>=0 && v.r<=8 && v.g>=0 && v.g<=8 && v.b>=0 && v.b<=8)
            g_wet_lights[g_wet_count++]=v;
    }
    fclose(f);
    LogMsg("[WET LIGHTS] Map %s: loaded %d from %s\n",map,g_wet_count,path);
}

static void UpdateWetLights(void) {
    int selected[WET_SOURCE_LIGHTS], i, j; float score[WET_SOURCE_LIGHTS], m[16], cx,cy,cz;
    typedef void (APIENTRY *get_float_t)(GLenum, GLfloat*);
    LoadWetLights();
    PatchRefGLDynamicLights();
    ((get_float_t)sys_glGetFloatv)(0x0BA6, m);
    cx=-(m[0]*m[12]+m[1]*m[13]+m[2]*m[14]);
    cy=-(m[4]*m[12]+m[5]*m[13]+m[6]*m[14]);
    cz=-(m[8]*m[12]+m[9]*m[13]+m[10]*m[14]);

    wet_light_t combined[WET_SOURCE_LIGHTS];
    int combined_id[WET_SOURCE_LIGHTS];
    int num_combined = 0;

    // 1. Forward+ Dynamic Lights Injection from ref_gl.dll
    HMODULE hRefGL = GetModuleHandleA("ref_gl.dll");
    if (hRefGL) {
        int num_dl = *(int*)((uintptr_t)hRefGL + 0x6ca38);
        char *dl_base = *(char**)((uintptr_t)hRefGL + 0x6ca3c);
        if (num_dl > 0 && dl_base) {
            for (int d = 0; d < num_dl && num_combined < WET_SOURCE_LIGHTS; d++) {
                char *dl = dl_base + d * 44;
                float *origin = (float*)dl;
                float *color = (float*)(dl + 12);
                float radius = *(float*)(dl + 24);
                if (radius > 15.0f) {
                    combined[num_combined].x = origin[0];
                    combined[num_combined].y = origin[1];
                    combined[num_combined].z = origin[2];
                    combined[num_combined].r = color[0] * 1.35f;
                    combined[num_combined].g = color[1] * 1.35f;
                    combined[num_combined].b = color[2] * 1.35f;
                    combined[num_combined].power = radius;
                    combined_id[num_combined] = -(d + 1);
                    num_combined++;
                }
            }
        }
    }

    // 2. Fill remaining slots with nearest static lights from map data
    int remaining = WET_SOURCE_LIGHTS - num_combined;
    if (remaining > 0) {
        for(i=0;i<remaining;i++) { selected[i]=-1; score[i]=1e30f; }
        for(i=0;i<g_wet_count;i++) {
            wet_light_t *l=&g_wet_lights[i];
            float x=l->x-cx,y=l->y-cy,z=l->z-cz;
            float d=(x*x+y*y+z*z)/(l->power*l->power);
            for(j=0;j<remaining;j++) if(d<score[j]) {
                int k; for(k=remaining-1;k>j;k--) {score[k]=score[k-1];selected[k]=selected[k-1];}
                score[j]=d; selected[j]=i; break;
            }
        }
        for(i=0;i<remaining;i++) {
            if (selected[i] >= 0) {
                combined[num_combined] = g_wet_lights[selected[i]];
                combined_id[num_combined++] = selected[i] + 1;
            }
        }
    }

    /* Keep outgoing and incoming lights concurrently for a short crossfade.
       Candidate identity is independent of its position in the sorted list. */
    {
        DWORD now = GetTickCount();
        float step = g_wet_transition_started ? (float)(now - g_wet_transition_time) / 180.0f : 1.0f;
        if (step > 1.0f) step = 1.0f;
        g_wet_transition_time = now;
        int matched_slots[WET_SOURCE_LIGHTS];
        for (i=0; i<WET_ACTIVE_LIGHTS; ++i) g_wet_transition[i].wanted=0;
        /* Reserve all continuing lights before recycling any fading slots. */
        for (i=0; i<num_combined; ++i) {
            matched_slots[i]=-1;
            for (j=0; j<WET_ACTIVE_LIGHTS; ++j) {
                wet_transition_t *t=&g_wet_transition[j];
                if (t->active && !t->wanted && t->id==combined_id[i]) {
                    float dx=t->light.x-combined[i].x, dy=t->light.y-combined[i].y, dz=t->light.z-combined[i].z;
                    if (combined_id[i] > 0 || dx*dx+dy*dy+dz*dz < 4096.0f) {
                        matched_slots[i]=j; t->wanted=1; break;
                    }
                }
            }
        }
        for (i=0; i<num_combined; ++i) {
            int slot=matched_slots[i];
            if (slot<0) {
                for (j=0; j<WET_ACTIVE_LIGHTS; ++j) if (!g_wet_transition[j].active) { slot=j; break; }
            }
            if (slot<0) {
                float weakest=2.0f;
                for (j=0; j<WET_ACTIVE_LIGHTS; ++j) if (!g_wet_transition[j].wanted && g_wet_transition[j].fade<weakest) {
                    weakest=g_wet_transition[j].fade; slot=j;
                }
            }
            if (slot>=0) {
                wet_transition_t *t=&g_wet_transition[slot];
                if (matched_slots[i]<0) t->fade=(combined_id[i]<0 || !g_wet_transition_started) ? 1.0f : 0.0f;
                t->active=1; t->wanted=1; t->id=combined_id[i]; t->light=combined[i];
            }
        }
        for (i=0;i<WET_ACTIVE_LIGHTS;i++) {
            wet_transition_t *t=&g_wet_transition[i];
            wet_light_t empty={0,0,0,0,0,0,1};
            wet_light_t *l=t->active ? &t->light : &empty;
            if (t->active) {
                /* Muzzle flashes and other engine dynamic lights are brief:
                   follow their actual lifetime instead of fading them in. */
                if (t->id < 0) t->fade = t->wanted ? 1.0f : 0.0f;
                else t->fade += t->wanted ? step : -step;
                if (t->fade>1.0f) t->fade=1.0f;
                if (t->fade<=0.0f && !t->wanted) { t->active=0; t->fade=0.0f; }
            }
            if(g_wet_pos[i]>=0) qglUniform3f(g_wet_pos[i],l->x,l->y,l->z);
            /* Static map lights are already represented in baked lightmaps;
               retain their localized contribution without doubling exposure. */
            if(g_wet_color[i]>=0) { float gain=(t->id>0 ? 0.50f : 1.0f)*t->fade;
                qglUniform3f(g_wet_color[i],l->r*gain,l->g*gain,l->b*gain); }
            if(g_wet_radius[i]>=0) qglUniform1f(g_wet_radius[i],t->active ? l->power : 1.0f);
        }
        g_wet_transition_started=1;
    }
    { static int logged=0; if (!logged && num_combined) {
        LogMsg("[WET LIGHTS] Camera %.1f %.1f %.1f; active lights %d (dyn=%d)\n",cx,cy,cz,num_combined, WET_SOURCE_LIGHTS - remaining);
        logged=1;
    }}
    g_wet_updated=1;
}


void APIENTRY hook_glActiveTextureARB(GLenum texture);

/* Load PNG texture using GDI+ */
static GLuint LoadNormalMapPNG(const char *path_in) {
    if (!fn_GdipLoadImageFromFile) return 0;
    char path[MAX_PATH];
    ResolveDataPath(path_in, path, sizeof(path));

    char full_path[MAX_PATH];
    GetCurrentDirectoryA(MAX_PATH, full_path);
    strcat(full_path, "\\");
    strcat(full_path, path);
    for (int k = 0; full_path[k]; k++) {
        if (full_path[k] == '/') full_path[k] = '\\';
    }
    
    WCHAR wpath[MAX_PATH];
    MultiByteToWideChar(CP_UTF8, 0, full_path, -1, wpath, MAX_PATH);
    
    GpImage *image = NULL;
    kstream_t *kst = NULL;
    int status;
    if (GetFileAttributesA(full_path) == INVALID_FILE_ATTRIBUTES && fn_GdipLoadImageFromStream && fn_CreateStreamOnHGlobal) {
        /* Duz dosya yok: PAK icinden bellege oku, IStream uzerinden yukle. */
        DWORD len = 0; unsigned char *buf = KpakRead(KpakRel(path_in), &len);
        status = -1;
        if (buf) {
            HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, len ? len : 1);
            void *dst = hg ? GlobalLock(hg) : NULL;
            if (dst) {
                memcpy(dst, buf, len); GlobalUnlock(hg);
                if (fn_CreateStreamOnHGlobal(hg, TRUE, &kst) != 0 || !kst) { kst = NULL; GlobalFree(hg); }
                else status = fn_GdipLoadImageFromStream(kst, &image);
            } else if (hg) GlobalFree(hg);
            free(buf);
        }
        if (status != 0 || !image) {
            if (kst) kst->lpVtbl->Release(kst);
            LogMsg("[NORMAL MAP ERROR] pak load failed for %s\n", KpakRel(path_in));
            return 0;
        }
    } else {
        status = fn_GdipLoadImageFromFile(wpath, &image);
        if (status != 0 || !image) {
            LogMsg("[NORMAL MAP ERROR] GdipLoadImageFromFile failed for %s (status %d)\n", full_path, status);
            return 0;
        }
    }

    UINT w = 0, h = 0;
    fn_GdipGetImageWidth(image, &w);
    fn_GdipGetImageHeight(image, &h);
    if (w == 0 || h == 0) {
        fn_GdipDisposeImage(image);
        if (kst) kst->lpVtbl->Release(kst);
        return 0;
    }

    RECT rect = {0, 0, (LONG)w, (LONG)h};
    BitmapData bdata;
    memset(&bdata, 0, sizeof(bdata));
    status = fn_GdipBitmapLockBits((GpBitmap*)image, &rect, 1, 0x26200A, &bdata);
    if (status != 0 || !bdata.Scan0) {
        fn_GdipDisposeImage(image);
        if (kst) kst->lpVtbl->Release(kst);
        return 0;
    }
    
    unsigned char *rgba = (unsigned char*)malloc(w * h * 4);
    unsigned char *src = (unsigned char*)bdata.Scan0;
    for (UINT y = 0; y < h; y++) {
        for (UINT x = 0; x < w; x++) {
            UINT idx = (y * w + x) * 4;
            rgba[idx + 0] = src[idx + 2];
            rgba[idx + 1] = src[idx + 1];
            rgba[idx + 2] = src[idx + 0];
            rgba[idx + 3] = src[idx + 3];
        }
    }
    
    fn_GdipBitmapUnlockBits((GpBitmap*)image, &bdata);
    fn_GdipDisposeImage(image);
    if (kst) kst->lpVtbl->Release(kst);

    GLuint tex = 0;
    GLint old_binding=0;
    typedef void (APIENTRY *getint_t)(GLenum, GLint*);
    ((getint_t)sys_glGetIntegerv)(0x8069,&old_binding);
    typedef void (APIENTRY *glGenTextures_t)(GLsizei, GLuint*);
    typedef void (APIENTRY *glBindTexture_t)(GLenum, GLuint);
    typedef void (APIENTRY *glTexImage2D_t)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
    typedef void (APIENTRY *glTexParameteri_t)(GLenum, GLenum, GLint);
    
    ((glGenTextures_t)sys_glGenTextures)(1, &tex);
    ((glBindTexture_t)sys_glBindTexture)(GL_TEXTURE_2D, tex);
    ((glTexImage2D_t)sys_glTexImage2D)(GL_TEXTURE_2D, 0, 4, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    ((glTexParameteri_t)sys_glTexParameteri)(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    ((glTexParameteri_t)sys_glTexParameteri)(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    ((glTexParameteri_t)sys_glTexParameteri)(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    ((glTexParameteri_t)sys_glTexParameteri)(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    ((glBindTexture_t)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)old_binding);
    free(rgba);
    LogMsg("[NORMAL MAP] Loaded %dx%d: %s -> GL Tex %u\n", w, h, path, tex);
    return tex;
}

static GLuint ResolveNormalMapForTexture(GLuint texnum) {
    if (texnum == 0 || texnum >= MAX_TRACKED_TEXTURES) return 0;
    if (g_checked_for_tex[texnum]) return g_normal_map_for_tex[texnum];
    
    static int s_res_log = 0;
    if (s_res_log < 30) {
        s_res_log++;
        LogMsg("[RESOLVE %d] Looking up texnum %u\n", s_res_log, texnum);
    }
    
    HMODULE hRefGL = GetModuleHandleA("ref_gl.dll");
    if (!hRefGL) return 0;
    
    uintptr_t base = (uintptr_t)hRefGL;
    int numtextures = *(int*)(base + 0x1295ec);
    kp_image_t *gltextures = (kp_image_t*)(base + 0x10a5e0);
    
    if (numtextures <= 0 || numtextures > 4096) return 0;
    
    const char *texname = NULL;
    for (int i = 0; i < numtextures; i++) {
        if ((GLuint)gltextures[i].texnum == texnum) {
            texname = gltextures[i].name;
            break;
        }
    }
    
    if (!texname || !texname[0]) {
        /* Not yet in list, don't mark as permanently checked yet */
        return 0;
    }
    
    g_checked_for_tex[texnum] = 1;
    
    char base_name[64];
    const char *p = strrchr(texname, '/');
    if (!p) p = strrchr(texname, '\\');
    p = (p) ? p + 1 : texname;
    strncpy(base_name, p, sizeof(base_name)-1);
    base_name[sizeof(base_name)-1] = 0;
    char *dot = strrchr(base_name, '.');
    if (dot) *dot = 0;
    
    for (int k = 0; base_name[k]; k++) {
        base_name[k] = (char)tolower((unsigned char)base_name[k]);
    }
    
    LogMsg("[RESOLVE NAME] texnum %u -> name '%s' -> stem '%s'\n", texnum, texname, base_name);
    
    GLuint norm_id = 0;
    /* Combined normal+mask assets preserve the existing RGB normals and add
       an alpha mask derived from the corresponding material image. */
    if (!_strnicmp(texname,"textures/",9)) {
        char safe[128], path[MAX_PATH]; size_t j=0; const char *q=texname+9;
        while(q[j] && q[j]!='.' && j+1<sizeof(safe)) {
            unsigned char c=(unsigned char)q[j];
            if(!isalnum(c) && c!='_' && c!='-' && c!='/' && c!='\\') break;
            safe[j]=(char)(c=='\\'?'/':tolower(c)); j++;
        }
        safe[j]=0;
        if(j && q[j]=='.' && strstr(safe,"..") == NULL) {
            { char rel[MAX_PATH]; snprintf(rel,sizeof(rel),"main/wetnorm/%s.png",safe); ResolveDataPath(rel,path,sizeof(path)); }
            if(DataExists(path)) {
                norm_id=LoadNormalMapPNG(path);
                if(norm_id) { g_has_wetmask[texnum]=1; LogMsg("[WET MASK] %s\n",path); }
            }
        }
    }
    for (int i = 0; !norm_id && i < NUM_NORMAL_ENTRIES; i++) {
        if (!strcmp(base_name, g_normal_registry[i].stem)) {
            norm_id = LoadNormalMapPNG(g_normal_registry[i].rel_path);
            break;
        }
    }
    
    g_normal_map_for_tex[texnum] = norm_id;
    
    char full_lower[256];
    strncpy(full_lower, texname, sizeof(full_lower)-1);
    full_lower[sizeof(full_lower)-1] = 0;
    for (int k = 0; full_lower[k]; k++) full_lower[k] = (char)tolower((unsigned char)full_lower[k]);
    g_is_metal_for_tex[texnum] = (strncmp(full_lower,"textures/metals/",16)==0) ? 1.0f : 0.0f;
    
    if (strstr(full_lower, "floor") || 
        strstr(full_lower, "flr") || 
        strstr(full_lower, "ground") || 
        strstr(full_lower, "road") || 
        strstr(full_lower, "street") || 
        strstr(full_lower, "asphalt") || 
        strstr(full_lower, "pave") || 
        strstr(full_lower, "pv_") || 
        strstr(full_lower, "_pv") || 
        strstr(full_lower, "c_pv") || 
        strstr(full_lower, "c_sr") || 
        strstr(full_lower, "dr_st") || 
        strstr(full_lower, "rf_sr") || 
        strstr(full_lower, "dr_sr") || 
        strstr(full_lower, "dr_pv") || 
        strstr(full_lower, "fl_pv") || 
        strstr(full_lower, "sidewalk") || 
        strstr(full_lower, "walk") || 
        strstr(full_lower, "curb") || 
        strstr(full_lower, "step") || 
        strstr(full_lower, "tile")) {
        g_is_floor_for_tex[texnum] = 1.0f;
    } else {
        g_is_floor_for_tex[texnum] = 0.0f;
    }
    
    if (norm_id) {
        LogMsg("[MATCH SUCCESS] Texture %u ('%s' -> '%s', is_floor=%.0f) bound to Normal Map ID %u!\n", 
               texnum, texname, base_name, g_is_floor_for_tex[texnum], norm_id);
    }
    return norm_id;
}

static const char *k_vert_shader = 
"#version 120\n"
"varying vec3 v_viewPos;\n"
"varying vec3 v_worldUp;\n"
"void main() {\n"
"    gl_TexCoord[0] = gl_MultiTexCoord0;\n"
"    gl_TexCoord[1] = gl_MultiTexCoord1;\n"
"    gl_Position = ftransform();\n"
"    gl_FrontColor = gl_Color;\n"
"    v_viewPos = (gl_ModelViewMatrix * gl_Vertex).xyz;\n"
"    v_worldUp = normalize((gl_ModelViewMatrix * vec4(0.0, 0.0, 1.0, 0.0)).xyz);\n"
"}\n";

static const char *k_frag_shader =
    "#version 120\n"
    "uniform sampler2D u_diffuse;\n"
    "uniform sampler2D u_lightmap;\n"
    "uniform sampler2D u_normalmap;\n"
    "uniform float u_has_wetmask;\n"
    "uniform float u_normal_scale;\n"
    "uniform vec3 u_lightdir;\n"
    "uniform float u_is_floor;\n"
    "uniform float u_is_metal;\n"
    "uniform mat4 u_ssr_prev_view;\n"
    "uniform mat4 u_ssr_inv_view;\n"
    "uniform sampler2D u_ssr_color;\n"
    "uniform sampler2D u_ssr_depth;\n"
    "uniform mat4 u_ssr_prev_proj; uniform mat4 u_ssr_prev_inv_proj;\n"
    "uniform float u_ssr_enabled;\n"
    "uniform vec3 u_ssr_size;\n"
    "uniform vec3 u_wet_pos[16];\n"
    "uniform vec3 u_wet_color[16];\n"
    "uniform float u_wet_radius[16];\n"
    "uniform float u_flashlight;\n"
    "varying vec3 v_viewPos;\n"
    "varying vec3 v_worldUp;\n"
    /* Texture-space value noise: the wet pattern is welded to the surface
       UVs, so it never slides when the camera moves. */
    "float kpHash(vec2 p) {\n"
    "    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453123);\n"
    "}\n"
    "float kpValueNoise(vec2 p) {\n"
    "    vec2 i = floor(p);\n"
    "    vec2 f = fract(p);\n"
    "    vec2 s = f * f * (3.0 - 2.0 * f);\n"
    "    float a = kpHash(i);\n"
    "    float b = kpHash(i + vec2(1.0, 0.0));\n"
    "    float c = kpHash(i + vec2(0.0, 1.0));\n"
    "    float d = kpHash(i + vec2(1.0, 1.0));\n"
    "    return mix(mix(a, b, s.x), mix(c, d, s.x), s.y);\n"
    "}\n"
    "float kpFbm(vec2 uv) {\n"
    "    float n1 = kpValueNoise(uv * 3.0 + vec2(1.7, 9.2));\n"
    "    float n2 = kpValueNoise(uv * 7.5 + vec2(8.3, 2.8) + n1 * 1.35);\n"
    "    return clamp(n1 * 0.62 + n2 * 0.38, 0.0, 1.0);\n"
    "}\n"
    "void main() {\n"
    "    vec2 uv = gl_TexCoord[0].st;\n"
    "    vec4 diff = texture2D(u_diffuse, uv);\n"
    "    vec3 light = texture2D(u_lightmap, gl_TexCoord[1].st).rgb;\n"
    "    vec3 dpdx = dFdx(v_viewPos), dpdy = dFdy(v_viewPos);\n"
    "    vec2 duvdx = dFdx(uv), duvdy = dFdy(uv);\n"
    "    vec3 crossN = cross(dpdx, dpdy);\n"
    "    vec3 N = dot(crossN, crossN) > 1e-10 ? normalize(crossN) : v_worldUp;\n"
    "    if (dot(N, -v_viewPos) < 0.0) N = -N;\n"
    "    float det = duvdx.x * duvdy.y - duvdx.y * duvdx.x;\n"
    "    vec3 t = dpdx * duvdy.y - dpdy * duvdx.y;\n"
    "    t -= N * dot(N, t);\n"
    "    vec3 T = dot(t,t) > 1e-10 ? normalize(t) * (det < 0.0 ? -1.0 : 1.0) : normalize(cross(abs(N.y) < 0.9 ? vec3(0.0,1.0,0.0) : vec3(1.0,0.0,0.0), N));\n"
    "    vec3 B = normalize(cross(N, T)) * (det < 0.0 ? -1.0 : 1.0);\n"
    "    vec4 normalSample = texture2D(u_normalmap, uv);\n"
    "    vec3 mapN = normalSample.xyz * 2.0 - 1.0;\n"
    "    mapN.xy *= u_normal_scale * 0.75;\n"
    "    mapN = normalize(mapN);\n"
    "    vec3 surfaceN = normalize(T * mapN.x + B * mapN.y + N * mapN.z);\n"
    "    vec3 V = normalize(-v_viewPos);\n"
    "    float ground = clamp(dot(N, v_worldUp), 0.0, 1.0);\n"
    /* A texture can be used on both walls and floors; geometry decides. */
    "    float isFloorSurface = smoothstep(0.55, 0.90, ground);\n"
    "    float lum = dot(diff.rgb, vec3(0.2126, 0.7152, 0.0722));\n"
    "    float cavity = clamp(1.0 - mapN.z, 0.0, 1.0);\n"
    "    float wetAlpha = smoothstep(0.10, 0.60, normalSample.a);\n"
    /* Texture-anchored puddle field: three octaves at different scales build
       broad pools, smaller damper patches and soft ragged edges. It is sampled
       in surface UVs, so it is welded to the floor and never swims with the
       camera. Coverage is deliberately partial: pools alternate with large
       clearly dry areas instead of a uniform gloss. */
    "    float wetNoise = kpFbm(uv);\n"
    "    float poolLarge = kpValueNoise(uv * 1.85 + vec2(3.1, 5.7));\n"
    "    float poolMid = kpValueNoise(uv * 4.60 + vec2(17.3, 2.9));\n"
    "    float poolFine = kpValueNoise(uv * 12.7 + vec2(6.4, 21.8));\n"
    "    float poolField = poolLarge * 0.55 + poolMid * 0.29 + poolFine * 0.16;\n"
    "    float bigPools = smoothstep(0.42, 0.64, poolField);\n"
    "    float smallPools = smoothstep(0.56, 0.72, poolMid * 0.62 + poolFine * 0.38) * 0.75;\n"
    "    float wetGate = max(bigPools, smallPools);\n"
    "    wetGate = clamp(wetGate * (0.80 + 0.28 * wetNoise), 0.0, 1.0);\n"
    "    float basePuddle = clamp(cavity * 0.90 + (1.0 - lum) * 0.40 + 0.10, 0.0, 1.0);\n"
    "    float dryPuddle = clamp(wetGate * (0.75 + 0.50 * basePuddle), 0.0, 1.0);\n"
    /* A painted wet mask is blended in when the material has one, but it only
       modulates the procedural pools - it never erases them. */
    "    float maskPuddle = max(wetAlpha * 1.10, dryPuddle * 0.80);\n"
    "    float puddleMask = mix(dryPuddle, max(maskPuddle, dryPuddle * 0.75), u_has_wetmask);\n"
    "    float puddle = isFloorSurface * clamp(puddleMask, 0.0, 1.0);\n"
    "    vec3 reflN = normalize(mix(surfaceN, N, puddle * 0.90));\n"
    "    float NdotV = clamp(dot(reflN, V), 0.0, 1.0);\n"
    /* Blend light directions continuously: a hard radius switch imprints a
       large dark circular boundary on world geometry. */
    "    vec3 directionSum = normalize(v_worldUp * 0.65 + N * 0.35);\n"
    "    for (int i = 0; i < 16; ++i) {\n"
    "        if (u_wet_radius[i] <= 5.0) continue;\n"
    "        vec3 delta = (gl_ModelViewMatrix * vec4(u_wet_pos[i], 1.0)).xyz - v_viewPos;\n"
    "        float dist = length(delta);\n"
    "        float falloff = clamp(1.0 - dist / u_wet_radius[i], 0.0, 1.0);\n"
    "        float intensity = clamp(dot(u_wet_color[i], vec3(0.2126, 0.7152, 0.0722)), 0.0, 2.0);\n"
    "        directionSum += delta / max(dist, 0.001) * (falloff * falloff * intensity);\n"
    "    }\n"
    "    vec3 dominantL = normalize(directionSum);\n"
    "    float SdotL = dot(surfaceN, dominantL);\n"
    "    float NdotL = max(dot(N, dominantL), 0.02);\n"
    "    float microShadow = clamp((SdotL + 0.15) / (NdotL + 0.15), 0.0, 1.0);\n"
    "    microShadow = mix(1.0, microShadow, clamp(cavity * 1.5, 0.0, 1.0));\n"
    "    float relief = clamp(0.70 + 0.50 * SdotL, 0.45, 1.30) * mix(0.55, 1.0, microShadow);\n"
    "    vec3 ambientLight = max(light, vec3(0.04, 0.04, 0.05));\n"
    "    vec3 softLight = pow(ambientLight, vec3(0.78));\n"
    "    float lm = dot(light, vec3(0.2126, 0.7152, 0.0722));\n"
    "    mat4 previousFromCurrent = u_ssr_prev_view * u_ssr_inv_view;\n"
    "    vec3 previousOrigin = (previousFromCurrent * vec4(v_viewPos, 1.0)).xyz;\n"
    "    vec3 previousNormal = u_ssr_enabled > 0.5 ? normalize(mat3(previousFromCurrent) * N) : N;\n"
    /* A previous-frame sample is usable only where this receiver was visible. */
    "    float historyConfidence = 0.0;\n"
    "    if (u_ssr_enabled > 0.5) {\n"
    "        vec4 hclip = u_ssr_prev_proj * vec4(previousOrigin, 1.0);\n"
    "        if (hclip.w > 0.0) {\n"
    "            vec2 huv = hclip.xy / hclip.w * 0.5 + 0.5;\n"
    "            float edge = min(min(huv.x,1.0-huv.x),min(huv.y,1.0-huv.y));\n"
    "            if (edge > 0.001) {\n"
    "                float hd = texture2D(u_ssr_depth,huv).r;\n"
    "                if (hd < 0.9999) {\n"
    "                    vec4 hp = u_ssr_prev_inv_proj * vec4(huv*2.0-1.0,hd*2.0-1.0,1.0);\n"
    "                    float hz = hp.z / hp.w;\n"
    "                    float tolerance = max(2.0,abs(previousOrigin.z)*0.015);\n"
    "                    historyConfidence = (1.0-smoothstep(tolerance,tolerance*2.0,abs(hz-previousOrigin.z))) * smoothstep(0.001,0.035,edge);\n"
    "                }\n"
    "            }\n"
    "        }\n"
    "    }\n"
    "    float rtaoOcc = 0.0;\n"
    "    float contactShadow = 1.0;\n"
    "    if (historyConfidence > 0.01) {\n"
    "        vec3 tangent = normalize(cross(previousNormal, abs(previousNormal.y) < 0.9 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0)));\n"
    "        vec3 bitangent = cross(previousNormal, tangent);\n"
    "        float aoRadius = 24.0;\n"
    "        vec2 aoDirs[8];\n"
    "        aoDirs[0] = vec2( 0.707,  0.707); aoDirs[1] = vec2(-0.707,  0.707);\n"
    "        aoDirs[2] = vec2( 0.707, -0.707); aoDirs[3] = vec2(-0.707, -0.707);\n"
    "        aoDirs[4] = vec2( 1.000,  0.000); aoDirs[5] = vec2(-1.000,  0.000);\n"
    "        aoDirs[6] = vec2( 0.000,  1.000); aoDirs[7] = vec2( 0.000, -1.000);\n"
    "        for (int k = 0; k < 8; ++k) {\n"
    "            float distRatio = (k < 4) ? 0.45 : 0.85;\n"
    "            vec3 sOffset = (tangent * aoDirs[k].x + bitangent * aoDirs[k].y + previousNormal * 0.5) * (aoRadius * distRatio);\n"
    "            vec3 sPos = previousOrigin + sOffset;\n"
    "            vec4 sClip = u_ssr_prev_proj * vec4(sPos, 1.0);\n"
    "            if (sClip.w > 0.0) {\n"
    "                vec2 sUV = sClip.xy / sClip.w * 0.5 + 0.5;\n"
    "                if (sUV.x > 0.005 && sUV.x < 0.995 && sUV.y > 0.005 && sUV.y < 0.995) {\n"
    "                    float depth = texture2D(u_ssr_depth, sUV).r;\n"
    "                    if (depth < 0.9999) {\n"
    "                        vec4 sScene = u_ssr_prev_inv_proj * vec4(sUV * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);\n"
    "                        vec3 hitGeom = sScene.xyz / sScene.w;\n"
    "                        vec3 diffGeom = hitGeom - previousOrigin;\n"
    "                        float hitDist = length(diffGeom);\n"
    "                        float ndotH = dot(previousNormal, diffGeom / max(hitDist, 0.01));\n"
    "                        if (ndotH > 0.10 && hitDist < aoRadius * 1.6) {\n"
    "                            rtaoOcc += (1.0 - hitDist / (aoRadius * 1.6)) * ndotH;\n"
    "                        }\n"
    "                    }\n"
    "                }\n"
    "            }\n"
    "        }\n"
    "        rtaoOcc = clamp(rtaoOcc * 0.28, 0.0, 0.85);\n"
    "        vec3 sRayDir = normalize(mat3(previousFromCurrent) * dominantL);\n"
    "        vec3 contactDir = normalize(sRayDir + previousNormal * max(-dot(previousNormal, sRayDir) + 0.20, 0.0));\n"
    "        vec3 shadowOrigin = previousOrigin + previousNormal * 0.7;\n"
    "        float shadowHit = 0.0;\n"
    "        for (int s = 0; s < 12; ++s) {\n"
    "            float sDist = 1.2 + float(s) * 1.5;\n"
    "            vec3 rPos = shadowOrigin + contactDir * sDist;\n"
    "            vec4 sClip = u_ssr_prev_proj * vec4(rPos, 1.0);\n"
    "            if (sClip.w <= 0.0) break;\n"
    "            vec2 sUV = sClip.xy / sClip.w * 0.5 + 0.5;\n"
    "            if (sUV.x < 0.005 || sUV.x > 0.995 || sUV.y < 0.005 || sUV.y > 0.995) break;\n"
    "            float depth = texture2D(u_ssr_depth, sUV).r;\n"
    "            if (depth < 0.9999) {\n"
    "                vec4 sScene = u_ssr_prev_inv_proj * vec4(sUV * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);\n"
    "                vec3 hitGeom = sScene.xyz / sScene.w;\n"
    "                float heightAbove = dot(hitGeom - previousOrigin, previousNormal);\n"
    "                if (heightAbove > 0.30) {\n"
    "                    float depthDiff = hitGeom.z - rPos.z;\n"
    "                    float maxThick = 5.0 + sDist * 0.45;\n"
    "                    if (depthDiff > 0.0 && depthDiff < maxThick) {\n"
    "                        float penumbra = (1.0 - smoothstep(1.0, 24.0, sDist)) * smoothstep(0.0, 1.8, depthDiff) * (1.0 - smoothstep(maxThick * 0.55, maxThick, depthDiff)) * smoothstep(0.30, 1.5, heightAbove);\n"
    "                        shadowHit = max(shadowHit, penumbra * 0.65);\n"
    "                        if (shadowHit > 0.80) break;\n"
    "                    }\n"
    "                }\n"
    "            }\n"
    "        }\n"
    "        contactShadow = 1.0 - shadowHit;\n"
    "    }\n"
    "    rtaoOcc *= historyConfidence;\n"
    "    contactShadow = mix(1.0,contactShadow,historyConfidence);\n"
    "    float totalAO = 1.0 - rtaoOcc;\n"
    "    float shadowFactor = min(contactShadow, totalAO);\n"
    /* Dry floor keeps only a faint matte response; puddles carry the mirror. */
    "    float dampGround = isFloorSurface * mix(0.015, 0.075, puddle);\n"
    "    float wallReflectivity = (1.0 - isFloorSurface) * max(clamp(cavity * 0.25 + (1.0 - lum) * 0.08, 0.0, 0.15), u_is_metal * 0.14);\n"
    "    float ssrMaterial = clamp(max(isFloorSurface * mix(0.03,1.0,smoothstep(0.10,0.55,puddle)), u_is_metal * 0.70),0.0,1.0);\n"
    "    float wetPuddle = smoothstep(0.20, 0.85, puddle);\n"
    "    float totalReflectivity = max(max(mix(dampGround, 0.95, wetPuddle), dampGround), wallReflectivity);\n"
    "    float F0 = mix(0.04, 0.26, wetPuddle);\n"
    "    float fresnel = F0 + (1.0 - F0) * pow(clamp(1.0 - NdotV, 0.0, 1.0), mix(4.0, 3.0, wetPuddle));\n"
    "    vec3 ssrHitColor = vec3(0.0);\n"
    "    float ssrHitWeight = 0.0;\n"
    "    if (historyConfidence > 0.01 && totalReflectivity > 0.04 && ssrMaterial > 0.05) {\n"
    "        vec3 rayNormal = normalize(mix(surfaceN,N,mix(0.80,0.98,puddle)));\n"
    "        vec3 currRayDir = normalize(reflect(normalize(v_viewPos), rayNormal));\n"
    "        vec3 rayDir = normalize(mat3(previousFromCurrent) * currRayDir);\n"
    "        if (dot(rayDir,previousNormal) > 0.03) {\n"
    "        vec3 ray = previousOrigin + previousNormal * 1.2;\n"
    "        vec3 originRay = ray;\n"
    "        float prevDelta = 0.0;\n"
    "        bool haveFront = false;\n"
    "        vec4 oclip = u_ssr_prev_proj * vec4(ray, 1.0);\n"
    "        if (oclip.w > 0.0) {\n"
    "            vec2 ouv = oclip.xy / oclip.w * 0.5 + 0.5;\n"
    "            if (ouv.x > 0.005 && ouv.x < 0.995 && ouv.y > 0.005 && ouv.y < 0.995) {\n"
    "                float od = texture2D(u_ssr_depth, ouv).r;\n"
    "                if (od < 0.9999) {\n"
    "                    vec4 os = u_ssr_prev_inv_proj * vec4(ouv * 2.0 - 1.0, od * 2.0 - 1.0, 1.0);\n"
    "                    prevDelta = os.z / os.w - ray.z;\n"
    "                    haveFront = prevDelta < 0.0;\n"
    "                }\n"
    "            }\n"
    "        }\n"
    "        for (int step = 0; step < 36; ++step) {\n"
    "            float stepDist = 3.0 + float(step) * 0.85;\n"
    "            vec3 oldRay = ray;\n"
    "            ray += rayDir * stepDist;\n"
    "            vec4 clip = u_ssr_prev_proj * vec4(ray, 1.0);\n"
    "            if (clip.w <= 0.0) break;\n"
    "            vec2 suv = clip.xy / clip.w * 0.5 + 0.5;\n"
    "            if (suv.x <= 0.005 || suv.x >= 0.995 || suv.y <= 0.005 || suv.y >= 0.995) break;\n"
    "            float depth = texture2D(u_ssr_depth, suv).r;\n"
    "            if (depth >= 0.9999) { haveFront = false; continue; }\n"
    "            vec4 scene = u_ssr_prev_inv_proj * vec4(suv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);\n"
    "            float deltaZ = scene.z / scene.w - ray.z;\n"
    "            float thickness = clamp(abs(ray.z) * 0.025, 4.0, 14.0);\n"
    "            if (step > 0 && haveFront && prevDelta < 0.0 && deltaZ >= 0.0) {\n"
    "                vec3 rA = oldRay; vec3 rB = ray;\n"
    "                for (int b = 0; b < 5; ++b) {\n"
    "                    vec3 mid = (rA + rB) * 0.5;\n"
    "                    vec4 mclip = u_ssr_prev_proj * vec4(mid, 1.0);\n"
    "                    vec2 muv = mclip.xy / max(mclip.w, 0.0001) * 0.5 + 0.5;\n"
    "                    float md = texture2D(u_ssr_depth, muv).r;\n"
    "                    vec4 ms = u_ssr_prev_inv_proj * vec4(muv * 2.0 - 1.0, md * 2.0 - 1.0, 1.0);\n"
    "                    if (md >= 0.9999 || ms.z / ms.w < mid.z) rA = mid; else rB = mid;\n"
    "                }\n"
    "                vec4 fclip = u_ssr_prev_proj * vec4(rB, 1.0);\n"
    "                vec2 fuv = fclip.xy / max(fclip.w, 0.0001) * 0.5 + 0.5;\n"
    "                float edge = smoothstep(0.005, 0.12, min(min(fuv.x, 1.0 - fuv.x), min(fuv.y, 1.0 - fuv.y)));\n"
    "                float distanceFade = smoothstep(5.0, 18.0, length(rB - originRay));\n"
    "                float fd = texture2D(u_ssr_depth,fuv).r;\n"
    "                vec4 fp = u_ssr_prev_inv_proj * vec4(fuv * 2.0 - 1.0,fd * 2.0 - 1.0,1.0);\n"
    "                float hitError = abs(fp.z / fp.w - rB.z);\n"
    "                float hitTolerance = clamp(abs(rB.z) * 0.005,1.5,5.0);\n"
    "                float hitQuality = (fd < 0.9999) ? 1.0-smoothstep(hitTolerance,hitTolerance*2.0,hitError) : 0.0;\n"
    "                if (hitQuality > 0.05) {\n"
    "                    ssrHitColor = texture2D(u_ssr_color, fuv).rgb;\n"
    "                    ssrHitWeight = edge * distanceFade * ssrMaterial * hitQuality * mix(1.0,0.25,u_is_metal*isFloorSurface);\n"
    "                    break;\n"
    "                }\n"
    "            }\n"
    "            prevDelta = deltaZ;\n"
    "            haveFront = deltaZ < 0.0;\n"
    "        }\n"
    "        }\n"
    "    }\n"
    "    vec3 R_world = reflect(-V, reflN);\n"
    "    float skyUp = clamp(dot(R_world, v_worldUp), 0.0, 1.0);\n"
    /* Off-screen fallback is a dark grey-blue card, not a bright sky sheet. */
    "    vec3 skyGradient = mix(vec3(0.030, 0.038, 0.055), vec3(0.115, 0.135, 0.175), skyUp);\n"
    /* Cap and compress the lightmap term: a bright texel may tint the
       reflection, but it can never flood whole puddles into flat white. */
    "    vec3 lmRefl = min(light, vec3(0.78));\n"
    "    lmRefl = lmRefl * lmRefl * 0.40 + vec3(0.015, 0.019, 0.028);\n"
    "    float lmMix = clamp(lm * 0.95, 0.0, 0.52);\n"
    "    vec3 envFallback = mix(skyGradient, lmRefl, lmMix);\n"
    /* UV-locked variation keeps the wet surface reading as texture instead of
       one uniform grey fill; it stays welded to the floor, not the camera. */
    "    envFallback *= mix(0.86, 1.10, wetNoise * 0.70 + poolField * 0.30);\n"
    "    envFallback *= mix(1.0, 1.22, isFloorSurface * wetPuddle);\n"
    "    vec3 finalRefl = mix(envFallback, ssrHitColor, ssrHitWeight * historyConfidence * 0.90);\n"
    "    vec3 reflection = finalRefl * (fresnel * totalReflectivity);\n"
    "    vec3 ssgiBounce = vec3(0.0);\n"
    "    if (historyConfidence > 0.01) {\n"
    "        vec4 fragClip = u_ssr_prev_proj * vec4(previousOrigin, 1.0);\n"
    "        if (fragClip.w > 0.0) {\n"
    "            vec2 scrUV = fragClip.xy / fragClip.w * 0.5 + 0.5;\n"
    "            vec2 texel = 1.0 / max(u_ssr_size.xy, vec2(1024.0, 768.0));\n"
    "            vec2 giOffsets[8];\n"
    "            giOffsets[0] = vec2( 8.0,   3.0); giOffsets[1] = vec2(-8.0,   4.0);\n"
    "            giOffsets[2] = vec2( 3.0,   9.0); giOffsets[3] = vec2(-4.0,  -9.0);\n"
    "            giOffsets[4] = vec2(16.0,  -6.0); giOffsets[5] = vec2(-15.0,  7.0);\n"
    "            giOffsets[6] = vec2( 6.0, -18.0); giOffsets[7] = vec2(-7.0,  17.0);\n"
    "            for (int g = 0; g < 8; ++g) {\n"
    "                vec2 tapUV = scrUV + giOffsets[g] * texel;\n"
    "                if (tapUV.x > 0.01 && tapUV.x < 0.99 && tapUV.y > 0.01 && tapUV.y < 0.99) {\n"
    "                    float tapDepth = texture2D(u_ssr_depth, tapUV).r;\n"
    "                    if (tapDepth < 0.9999) {\n"
    "                        vec4 tapScene = u_ssr_prev_inv_proj * vec4(tapUV * 2.0 - 1.0, tapDepth * 2.0 - 1.0, 1.0);\n"
    "                        vec3 tapPos = tapScene.xyz / tapScene.w;\n"
    "                        vec3 toTap = tapPos - previousOrigin;\n"
    "                        float tapDist = length(toTap);\n"
    "                        if (tapDist > 1.0 && tapDist < 90.0) {\n"
    "                            vec3 tapDir = toTap / tapDist;\n"
    "                            float NdotTap = max(dot(previousNormal, tapDir), 0.0);\n"
    "                            vec3 tapColor = texture2D(u_ssr_color, tapUV).rgb;\n"
    "                            float tapLum = dot(tapColor, vec3(0.299, 0.587, 0.114));\n"
    "                            float bounceFactor = (NdotTap / (1.0 + tapDist * 0.04)) * clamp(tapLum * 2.0, 0.1, 2.5);\n"
    "                            ssgiBounce += tapColor * (bounceFactor * 0.08);\n"
    "                        }\n"
    "                    }\n"
    "                }\n"
    "            }\n"
    "        }\n"
    "    }\n"
    "    ssgiBounce *= historyConfidence;\n"
    "    vec3 H = normalize(dominantL + V);\n"
    "    float spec = pow(max(dot(reflN, H), 0.0), mix(24.0, mix(16.0, 120.0, wetPuddle), isFloorSurface));\n"
    "    float floorSheen = mix(0.02, 0.85, wetPuddle);\n"
    "    vec3 sheen = softLight * spec * mix(0.08, floorSheen, isFloorSurface) * shadowFactor;\n"
    "    vec3 pointDiffuse = vec3(0.0);\n"
    "    vec3 pointSpec = vec3(0.0);\n"
    "    for (int i = 0; i < 16; ++i) {\n"
    "        if (u_wet_radius[i] <= 5.0) continue;\n"
    "        vec3 lightView = (gl_ModelViewMatrix * vec4(u_wet_pos[i], 1.0)).xyz;\n"
    "        vec3 delta = lightView - v_viewPos;\n"
    "        float distanceToLight = length(delta);\n"
    "        if (distanceToLight >= u_wet_radius[i]) continue;\n"
    "        vec3 pointL = delta / max(distanceToLight, 0.001);\n"
    "        vec3 pointH = normalize(pointL + V);\n"
    "        float falloff = clamp(1.0 - distanceToLight / max(u_wet_radius[i], 1.0), 0.0, 1.0);\n"
    "        falloff = falloff * falloff;\n"
    "        float pNdotL = max(dot(surfaceN, pointL), 0.0);\n"
    "        pointDiffuse += u_wet_color[i] * (falloff * pNdotL * 1.35);\n"
    "        float highlight = pow(max(dot(reflN, pointH), 0.0), mix(22.0, mix(16.0, 96.0, wetPuddle), isFloorSurface));\n"
    "        pointSpec += u_wet_color[i] * (falloff * max(dot(N, pointL), 0.0) * highlight);\n"
    "    }\n"
    "    pointSpec *= mix(0.15, mix(0.03, 1.35, wetPuddle), isFloorSurface) * shadowFactor;\n"
    "    vec3 flashDiffuse = vec3(0.0);\n"
    "    vec3 flashSpec = vec3(0.0);\n"
    "    if (u_flashlight > 0.01) {\n"
    "        vec3 fOrigin = vec3(3.5, -4.0, -1.0);\n"
    "        vec3 fForward = normalize(vec3(0.0, 0.0, -450.0) - fOrigin);\n"
    "        vec3 fToFrag = v_viewPos - fOrigin;\n"
    "        float fDist = length(fToFrag);\n"
    "        if (fDist < 900.0) {\n"
    "            vec3 fL = fToFrag / max(fDist, 0.001);\n"
    "            float fCos = dot(fL, fForward);\n"
    "            if (fCos > 0.76) {\n"
    "                float mainSpot = smoothstep(0.88, 0.97, fCos);\n"
    "                float spillSpot = smoothstep(0.76, 0.88, fCos) * 0.20;\n"
    "                float fSpot = max(mainSpot, spillSpot);\n"
    "                float fNorm = fDist / 900.0;\n"
    "                float distFactor = clamp(1.0 - fNorm * fNorm, 0.0, 1.0);\n"
    "                float fAtten = distFactor / (1.5 + 0.003 * fDist + 0.000015 * fDist * fDist);\n"
    "                float fNdotL = max(dot(surfaceN, -fL), 0.0);\n"
    "                float fWrap = max(dot(surfaceN, -fL) * 0.70 + 0.30, 0.0);\n"
    "                float fDiff = mix(fNdotL, fWrap, 0.25);\n"
    "                vec3 fH = normalize(-fL + V);\n"
    "                float fHighlight = pow(max(dot(reflN, fH), 0.0), mix(24.0, mix(16.0, 110.0, wetPuddle), isFloorSurface));\n"
    "                vec3 fCol = vec3(1.15, 1.10, 1.02) * u_flashlight;\n"
    "                flashDiffuse = fCol * (fSpot * fAtten * fDiff * 1.35);\n"
    "                flashSpec = fCol * (fSpot * fAtten * fHighlight * mix(0.15, mix(0.02, 1.30, wetPuddle), isFloorSurface));\n"
    "            }\n"
    "        }\n"
    "    }\n"
    "    vec3 vRayDir = normalize(v_viewPos);\n"
    "    float vRayLen = length(v_viewPos);\n"
    "    vec3 volumetricGlow = vec3(0.0);\n"
    "    for (int i = 0; i < 16; ++i) {\n"
    "        if (u_wet_radius[i] <= 60.0) continue;\n"
    "        vec3 lView = (gl_ModelViewMatrix * vec4(u_wet_pos[i], 1.0)).xyz;\n"
    "        float tClosest = clamp(dot(lView, vRayDir), 0.0, vRayLen);\n"
    "        vec3 pClosest = vRayDir * tClosest;\n"
    "        float dPerp = length(lView - pClosest);\n"
    "        float dEff = max(dPerp, 30.0);\n"
    "        float scatter = (atan((vRayLen - tClosest) / dEff) - atan(-tClosest / dEff)) / dEff;\n"
    "        volumetricGlow += u_wet_color[i] * (scatter * 14.0);\n"
    "    }\n"
    "    if (u_flashlight > 0.01) {\n"
    "        float fRayDot = dot(vRayDir, vec3(0.0, 0.0, -1.0));\n"
    "        float beamHaze = pow(max(fRayDot, 0.0), 12.0) * clamp(vRayLen / 700.0, 0.0, 1.0) * 0.035 * u_flashlight;\n"
    "        volumetricGlow += vec3(1.10, 1.08, 1.04) * beamHaze;\n"
    "    }\n"
    "    vec3 baseLM = diff.rgb * (softLight * (1.20 * relief) * shadowFactor + ssgiBounce);\n"
    "    vec3 finalDiffuse = baseLM + diff.rgb * (pointDiffuse * 1.10 + flashDiffuse);\n"
    /* Wet ground darkens and saturates slightly; dry ground stays matte. */
    "    finalDiffuse *= mix(1.0, 0.72, isFloorSurface * wetPuddle);\n"
    "    vec3 finalSpec = sheen + reflection + pointSpec + flashSpec;\n"
    "    vec3 combined = finalDiffuse + finalSpec + volumetricGlow * 0.09;\n"
    "    combined = clamp(combined, 0.0, 2.0);\n"
    "    vec3 tonemapped = (combined * (vec3(1.0) + combined * 0.18)) / (combined + vec3(0.78)) * 0.96;\n"
    "    gl_FragColor = vec4(tonemapped, diff.a * gl_Color.a);\n"
    "}\n"
;

static void CreateDefaultNormalTexture(void) {
    if (g_default_normal_tex) return;
    unsigned char flat_normal[4] = {128, 128, 255, 255};
    typedef void (APIENTRY *glGenTextures_t)(GLsizei, GLuint*);
    typedef void (APIENTRY *glBindTexture_t)(GLenum, GLuint);
    typedef void (APIENTRY *glTexImage2D_t)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
    typedef void (APIENTRY *glTexParameteri_t)(GLenum, GLenum, GLint);
    
    ((glGenTextures_t)sys_glGenTextures)(1, &g_default_normal_tex);
    ((glBindTexture_t)sys_glBindTexture)(GL_TEXTURE_2D, g_default_normal_tex);
    ((glTexImage2D_t)sys_glTexImage2D)(GL_TEXTURE_2D, 0, 4, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, flat_normal);
    ((glTexParameteri_t)sys_glTexParameteri)(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    ((glTexParameteri_t)sys_glTexParameteri)(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    LogMsg("[NORMAL MAP] Default flat normal map created: ID %u\n", g_default_normal_tex);
}

static void InitGLSLPipeline(void) {
    CreateDefaultNormalTexture();
    if (g_normal_program) return;
    
    if (!qglCreateShader || !qglCreateProgram) {
        LogMsg("[GLSL] Shader functions not found\n");
        return;
    }
    
    GLuint vshader = qglCreateShader(GL_VERTEX_SHADER);
    qglShaderSource(vshader, 1, &k_vert_shader, NULL);
    qglCompileShader(vshader);
    
    GLuint fshader = qglCreateShader(GL_FRAGMENT_SHADER);
    qglShaderSource(fshader, 1, &k_frag_shader, NULL);
    qglCompileShader(fshader);
    
    GLint status = 0;
    qglGetShaderiv(fshader, GL_COMPILE_STATUS, &status);
    if (!status) {
        char err[1024];
        qglGetShaderInfoLog(fshader, sizeof(err), NULL, err);
        LogMsg("[GLSL ERROR] Fragment compile failed: %s\n", err);
        return;
    }
    
    g_normal_program = qglCreateProgram();
    qglAttachShader(g_normal_program, vshader);
    qglAttachShader(g_normal_program, fshader);
    qglLinkProgram(g_normal_program);
    
    qglGetProgramiv(g_normal_program, GL_LINK_STATUS, &status);
    if (!status) {
        char err[1024];
        qglGetProgramInfoLog(g_normal_program, sizeof(err), NULL, err);
        LogMsg("[GLSL ERROR] Link failed: %s\n", err);
        g_normal_program = 0;
        return;
    }
    
    loc_diffuse = qglGetUniformLocation(g_normal_program, "u_diffuse");
    loc_lightmap = qglGetUniformLocation(g_normal_program, "u_lightmap");
    loc_normalmap = qglGetUniformLocation(g_normal_program, "u_normalmap");
    loc_normal_scale = qglGetUniformLocation(g_normal_program, "u_normal_scale");
    loc_lightdir = qglGetUniformLocation(g_normal_program, "u_lightdir");
    loc_is_floor = qglGetUniformLocation(g_normal_program, "u_is_floor");
    loc_is_metal = qglGetUniformLocation(g_normal_program, "u_is_metal");
    loc_wetmask = qglGetUniformLocation(g_normal_program, "u_has_wetmask");
    loc_ssr_color=qglGetUniformLocation(g_normal_program,"u_ssr_color");
    loc_ssr_depth=qglGetUniformLocation(g_normal_program,"u_ssr_depth");
    loc_ssr_enabled=qglGetUniformLocation(g_normal_program,"u_ssr_enabled");
    loc_ssr_size=qglGetUniformLocation(g_normal_program,"u_ssr_size");
    loc_ssr_prev_view=qglGetUniformLocation(g_normal_program,"u_ssr_prev_view");
    loc_ssr_prev_proj=qglGetUniformLocation(g_normal_program,"u_ssr_prev_proj");
    loc_ssr_prev_inv_proj=qglGetUniformLocation(g_normal_program,"u_ssr_prev_inv_proj");
    loc_ssr_inv_view=qglGetUniformLocation(g_normal_program,"u_ssr_inv_view");
    loc_flashlight=qglGetUniformLocation(g_normal_program,"u_flashlight");
    { int i; char name[32]; for(i=0;i<WET_ACTIVE_LIGHTS;i++) {
        sprintf(name,"u_wet_pos[%d]",i); g_wet_pos[i]=qglGetUniformLocation(g_normal_program,name);
        sprintf(name,"u_wet_color[%d]",i); g_wet_color[i]=qglGetUniformLocation(g_normal_program,name);
        sprintf(name,"u_wet_radius[%d]",i); g_wet_radius[i]=qglGetUniformLocation(g_normal_program,name);
    }}
    
    LogMsg("[GLSL SUCCESS] Kingpin GLSL Normal Mapping Program linked! (Prog ID: %u)\n", g_normal_program);
}

PROC WINAPI hook_wglGetProcAddress(LPCSTR lpszProc) {
    if (!strcmp(lpszProc, "glActiveTextureARB")) return (PROC)hook_glActiveTextureARB;
    typedef PROC (WINAPI *wglGetProcAddress_t)(LPCSTR);
    return ((wglGetProcAddress_t)sys_wglGetProcAddress)(lpszProc);
}

HGLRC WINAPI hook_wglCreateContext(HDC hdc) {
    typedef HGLRC (WINAPI *wglCreateContext_t)(HDC);
    return ((wglCreateContext_t)sys_wglCreateContext)(hdc);
}

/* Retain engine vertex lighting, gently lift deep model shadows, and add
   the flashlight. World surfaces use the separate lightmap program. */
static const char *k_actor_vs =
"#version 120\n"
"varying vec3 vp;\n"
"void main(){ gl_Position=ftransform(); gl_TexCoord[0]=gl_MultiTexCoord0; gl_FrontColor=gl_Color; vp=(gl_ModelViewMatrix*gl_Vertex).xyz; gl_FogFragCoord=abs(vp.z); }\n";
static const char *k_actor_fs =
"#version 120\n"
"uniform sampler2D diffuseMap; uniform int fogMode; uniform float flashlight; varying vec3 vp;\n"
"void main(){\n"
" vec4 tex=texture2D(diffuseMap,gl_TexCoord[0].st); vec4 base=tex*gl_Color;\n"
" base.rgb=tex.rgb*(gl_Color.rgb*0.90+vec3(0.10));\n"
" vec3 cr=cross(dFdx(vp),dFdy(vp)); float ll=dot(cr,cr); vec3 N=ll>1e-10?normalize(cr):normalize(-vp);\n"
" if(dot(N,-vp)<0.0) N=-N;\n"
" vec3 origin=vec3(3.5,-4.0,-1.0); vec3 toP=vp-origin; float dist=length(toP);\n"
" vec3 dir=toP/max(dist,0.001); vec3 fw=normalize(vec3(0.0,0.0,-450.0)-origin); float c=dot(dir,fw);\n"
" float spot=max(smoothstep(0.88,0.97,c),smoothstep(0.76,0.88,c)*0.20);\n"
" float range=clamp(1.0-(dist/900.0)*(dist/900.0),0.0,1.0);\n"
" float atten=range/(1.5+0.003*dist+0.000015*dist*dist);\n"
" float ndl=max(dot(N,-dir),0.0); float wrapped=max(dot(N,-dir)*0.70+0.30,0.0);\n"
" vec3 extra=tex.rgb*vec3(1.15,1.10,1.02)*spot*atten*mix(ndl,wrapped,0.25)*1.35*flashlight;\n"
" vec3 rgb=base.rgb+extra;\n"
" if(fogMode!=0){ float f=1.0; float z=gl_FogFragCoord;\n"
" if(fogMode==1) f=(gl_Fog.end-z)*gl_Fog.scale; else if(fogMode==2) f=exp(-gl_Fog.density*z); else f=exp(-gl_Fog.density*gl_Fog.density*z*z);\n"
" rgb=mix(gl_Fog.color.rgb,rgb,clamp(f,0.0,1.0)); }\n"
" gl_FragColor=vec4(rgb,base.a); }\n";
static void InitActorProgram(void) {
    GLint ok=0; GLuint vs,fs;
    if (g_actor_program || !qglCreateShader || !qglCreateProgram) return;
    vs=qglCreateShader(GL_VERTEX_SHADER); qglShaderSource(vs,1,&k_actor_vs,NULL); qglCompileShader(vs);
    qglGetShaderiv(vs,GL_COMPILE_STATUS,&ok); if(!ok) { char e[1024]; qglGetShaderInfoLog(vs,sizeof(e),NULL,e); LogMsg("[ACTOR GLSL ERROR] vertex %s\n",e); return; }
    fs=qglCreateShader(GL_FRAGMENT_SHADER); qglShaderSource(fs,1,&k_actor_fs,NULL); qglCompileShader(fs);
    qglGetShaderiv(fs,GL_COMPILE_STATUS,&ok); if(!ok) { char e[1024]; qglGetShaderInfoLog(fs,sizeof(e),NULL,e); LogMsg("[ACTOR GLSL ERROR] fragment %s\n",e); return; }
    g_actor_program=qglCreateProgram(); qglAttachShader(g_actor_program,vs); qglAttachShader(g_actor_program,fs); qglLinkProgram(g_actor_program);
    qglGetProgramiv(g_actor_program,GL_LINK_STATUS,&ok); if(!ok) {char e[1024];qglGetProgramInfoLog(g_actor_program,sizeof(e),NULL,e);LogMsg("[ACTOR GLSL ERROR] link %s\n",e);g_actor_program=0;return;}
    g_actor_diffuse=qglGetUniformLocation(g_actor_program,"diffuseMap"); g_actor_fogmode=qglGetUniformLocation(g_actor_program,"fogMode"); g_actor_flash=qglGetUniformLocation(g_actor_program,"flashlight");
    LogMsg("[ACTOR GLSL] flashlight program ready\n");
}
static int IsActorTexture(GLuint tex) {
    HMODULE mod; int n,i; kp_image_t *images; const char *name;
    if (!tex || tex>=MAX_TRACKED_TEXTURES) return 0;
    if(g_actor_tex_class[tex]) return g_actor_tex_class[tex]==2;
    mod=GetModuleHandleA("ref_gl.dll"); if(!mod) return 0;
    n=*(int*)((uintptr_t)mod+0x1295ec); if(n<=0 || n>4096) return 0;
    images=(kp_image_t*)((uintptr_t)mod+0x10a5e0);
    for(i=0;i<n;i++) if((GLuint)images[i].texnum==tex) {
        name=images[i].name;
        g_actor_tex_class[tex]=(_strnicmp(name,"models/actors/",sizeof("models/actors/")-1)==0 ||
            _strnicmp(name,"models/props/",sizeof("models/props/")-1)==0 ||
            _strnicmp(name,"models/weapons/e_",sizeof("models/weapons/e_")-1)==0)?2:1;
        return g_actor_tex_class[tex]==2;
    }
    return 0;
}

/* Separate water pass: opaque scene capture for mild refraction, previous
   frame depth/color for screen-space reflections. No source assets are changed. */
static const char *k_water_vs =
"#version 120\n"
"varying vec3 viewPos; varying vec3 worldPos; varying vec3 worldUp;\n"
"uniform mat4 invView;\n"
"void main(){gl_Position=ftransform(); gl_TexCoord[0]=gl_MultiTexCoord0; gl_FrontColor=gl_Color;"
"viewPos=(gl_ModelViewMatrix*gl_Vertex).xyz; worldPos=(invView*vec4(viewPos,1.0)).xyz;"
"worldUp=normalize((gl_ModelViewMatrix*vec4(0.0,0.0,1.0,0.0)).xyz); gl_FogFragCoord=abs(viewPos.z);}\n";
static const char *k_water_fs =
"#version 120\n"
"uniform sampler2D diffuseMap,sceneMap,historyColor,historyDepth;\n"
"uniform mat4 prevView,invView,prevProj,prevInvProj;\n"
"uniform vec3 screenOrigin,screenSize; uniform float waterTime,historyValid,fogMode,debugMode;\n"
"varying vec3 viewPos; varying vec3 worldPos; varying vec3 worldUp;\n"
"void main(){\n"
" vec2 wp=worldPos.xy; float tm=waterTime;\n"
" float w1=sin(wp.x*0.031+wp.y*0.018+tm*0.70);\n"
" float w2=sin(wp.x*0.012-wp.y*0.034-tm*0.53);\n"
" float w3=sin(wp.x*0.057-wp.y*0.021+tm*0.39);\n"
" vec2 ripple=vec2(w1*0.55+w2*0.32,w2*0.50+w3*0.22);\n"
" vec3 N=normalize(mat3(gl_ModelViewMatrix)*vec3(ripple.x*0.09,ripple.y*0.09,1.0));\n"
" vec3 V=normalize(-viewPos); if(dot(N,V)<0.0) N=-N;\n"
" float fres=pow(1.0-clamp(dot(N,V),0.0,1.0),5.0);\n"
" vec2 suv=(gl_FragCoord.xy-screenOrigin.xy)/screenSize.xy;\n"
" vec2 distortion=ripple*vec2(2.4/screenSize.x,2.4/screenSize.y);\n"
" vec3 refractColor=texture2D(sceneMap,clamp(suv+distortion,vec2(0.002),vec2(0.998))).rgb;\n"
" vec3 tex=texture2D(diffuseMap,gl_TexCoord[0].st).rgb;\n"
" float texLum=dot(tex,vec3(0.299,0.587,0.114));\n"
" vec3 body=vec3(0.025,0.066,0.077)+texLum*vec3(0.035,0.050,0.046);\n"
" body*=0.94+0.06*w1*w2;\n"
" mat4 pfc=prevView*invView; vec3 origin=(pfc*vec4(viewPos,1.0)).xyz;\n"
" vec3 pn=normalize(mat3(pfc)*N); vec3 rd=normalize(mat3(pfc)*reflect(normalize(viewPos),N));\n"
" vec3 reflected=vec3(0.055,0.082,0.105); float hit=0.0;\n"
" if(historyValid>0.5 && dot(rd,pn)>0.015){\n"
"  vec3 ray=origin+pn*1.5; float previous=-1.0; bool front=false;\n"
"  for(int i=0;i<28;i++){float stepSize=4.0+float(i)*1.1; vec3 oldRay=ray; ray+=rd*stepSize;\n"
"   vec4 clip=prevProj*vec4(ray,1.0); if(clip.w<=0.0) break; vec2 uv=clip.xy/clip.w*0.5+0.5;\n"
"   if(uv.x<0.005||uv.y<0.005||uv.x>0.995||uv.y>0.995) break;\n"
"   float depth=texture2D(historyDepth,uv).r; if(depth>=0.99999){front=false;continue;}\n"
"   vec4 q=prevInvProj*vec4(uv*2.0-1.0,depth*2.0-1.0,1.0); vec3 point=q.xyz/q.w;\n"
"   float dz=point.z-ray.z; float thick=clamp(abs(ray.z)*0.02,3.0,11.0);\n"
"   if(i>0&&front&&previous<0.0&&dz>=0.0){\n"
"    vec3 lo=oldRay;vec3 hi=ray;\n"
"    for(int j=0;j<5;j++){vec3 mid=(lo+hi)*0.5;vec4 mc=prevProj*vec4(mid,1.0);vec2 mu=mc.xy/max(mc.w,0.0001)*0.5+0.5;float md=texture2D(historyDepth,mu).r;vec4 mq=prevInvProj*vec4(mu*2.0-1.0,md*2.0-1.0,1.0);if(md>=0.99999||mq.z/mq.w<mid.z)lo=mid;else hi=mid;}\n"
"    vec4 hc=prevProj*vec4(hi,1.0);vec2 hu=hc.xy/max(hc.w,0.0001)*0.5+0.5;float hd=texture2D(historyDepth,hu).r;vec4 hq=prevInvProj*vec4(hu*2.0-1.0,hd*2.0-1.0,1.0);vec3 hp=hq.xyz/hq.w;\n"
"    float edge=smoothstep(0.005,0.08,min(min(hu.x,1.0-hu.x),min(hu.y,1.0-hu.y)));float err=abs(hp.z-hi.z);float tolerance=clamp(abs(hi.z)*0.006,2.0,6.0);\n"
"    if(hd<0.99999&&dot(hp-origin,pn)>2.0&&err<tolerance*2.0){hit=edge*(1.0-smoothstep(tolerance,tolerance*2.0,err));reflected=texture2D(historyColor,hu+distortion*0.55).rgb;break;}\n"
"   }\n"
"   previous=dz; front=dz<0.0;\n"
"  }\n"
" }\n"
" vec3 fallback=vec3(0.045,0.071,0.087); reflected=mix(fallback,reflected,hit);\n"
" float reflectAmount=clamp(0.45+fres*0.36,0.45,0.76);\n"
" vec3 surface=mix(body,reflected,reflectAmount);\n"
" float glint=pow(max(dot(reflect(-normalize(vec3(0.25,-0.18,0.95)),N),V),0.0),55.0);\n"
" surface+=vec3(0.085,0.092,0.090)*glint;\n"
" float rippleLight=pow(clamp(0.5+0.24*w1+0.18*w2,0.0,1.0),4.0)*0.018;\n"
" surface+=vec3(0.55,0.75,0.80)*rippleLight;\n"
" vec3 color=mix(surface,refractColor,0.20);\n"
" if(fogMode>0.5){float z=gl_FogFragCoord;float f=1.0; if(fogMode<1.5)f=(gl_Fog.end-z)*gl_Fog.scale;else if(fogMode<2.5)f=exp(-gl_Fog.density*z);else f=exp(-gl_Fog.density*gl_Fog.density*z*z);color=mix(gl_Fog.color.rgb,color,clamp(f,0.0,1.0));}\n"
" if(debugMode>0.5 && debugMode<1.5)color=vec3(hit); else if(debugMode>1.5 && debugMode<2.5)color=refractColor; else if(debugMode>2.5)color=reflected;\n"
" gl_FragColor=vec4(clamp(color,0.0,1.0),gl_Color.a);}\n";
static void InitWaterProgram(void) {
    GLuint vs,fs; GLint ok=0; char err[1024];
    if(g_water_program||!qglCreateShader||!qglCreateProgram)return;
    vs=qglCreateShader(GL_VERTEX_SHADER);qglShaderSource(vs,1,&k_water_vs,NULL);qglCompileShader(vs);qglGetShaderiv(vs,GL_COMPILE_STATUS,&ok);
    if(!ok){qglGetShaderInfoLog(vs,sizeof(err),NULL,err);LogMsg("[WATER GLSL ERROR] vertex %s\n",err);return;}
    fs=qglCreateShader(GL_FRAGMENT_SHADER);qglShaderSource(fs,1,&k_water_fs,NULL);qglCompileShader(fs);qglGetShaderiv(fs,GL_COMPILE_STATUS,&ok);
    if(!ok){qglGetShaderInfoLog(fs,sizeof(err),NULL,err);LogMsg("[WATER GLSL ERROR] fragment %s\n",err);return;}
    g_water_program=qglCreateProgram();qglAttachShader(g_water_program,vs);qglAttachShader(g_water_program,fs);qglLinkProgram(g_water_program);qglGetProgramiv(g_water_program,GL_LINK_STATUS,&ok);
    if(!ok){qglGetProgramInfoLog(g_water_program,sizeof(err),NULL,err);LogMsg("[WATER GLSL ERROR] link %s\n",err);g_water_program=0;return;}
    LogMsg("[WATER GLSL] reflection and refraction ready\n");
}
static int CaptureWaterScene(void) {
    typedef void (APIENTRY *getint_t)(GLenum,GLint*); typedef void (APIENTRY *bind_t)(GLenum,GLuint);
    typedef void (APIENTRY *gen_t)(GLsizei,GLuint*); typedef void (APIENTRY *param_t)(GLenum,GLenum,GLint);
    typedef void (APIENTRY *copy_t)(GLenum,GLint,GLenum,GLint,GLint,GLsizei,GLsizei,GLint);
    typedef void (APIENTRY *sub_t)(GLenum,GLint,GLint,GLint,GLint,GLint,GLsizei,GLsizei);
    GLint vp[4],old=0; int resize;
    if(g_water_captured)return 1;
    ((getint_t)sys_glGetIntegerv)(0x0BA2,vp);if(vp[2]<=0||vp[3]<=0||vp[2]>8192||vp[3]>8192)return 0;
    if(!g_water_scene)((gen_t)sys_glGenTextures)(1,&g_water_scene);
    resize=g_water_width!=vp[2]||g_water_height!=vp[3];
    sys_qglActiveTexture(GL_TEXTURE2);((getint_t)sys_glGetIntegerv)(0x8069,&old);((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,g_water_scene);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    ((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);((param_t)sys_glTexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
    if(resize)((copy_t)sys_glCopyTexImage2D)(GL_TEXTURE_2D,0,GL_RGBA,vp[0],vp[1],vp[2],vp[3],0);
    else ((sub_t)sys_glCopyTexSubImage2D)(GL_TEXTURE_2D,0,0,0,vp[0],vp[1],vp[2],vp[3]);
    ((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)old);sys_qglActiveTexture(g_active_unit);
    g_water_width=vp[2];g_water_height=vp[3];g_water_captured=1;return 1;
}
static void BeginWaterProgram(void) {
    typedef void (APIENTRY *getint_t)(GLenum,GLint*);typedef void (APIENTRY *bind_t)(GLenum,GLuint);
    GLint vp[4],fog=0;int fogmode=0,history;
    if(!g_water_program||!sys_qglActiveTexture||!qglUniformMatrix4fv)return;
    { GLint units=0; ((getint_t)sys_glGetIntegerv)(0x8872,&units); if(units<5)return; }
    if(!g_ssr_frame_world)SSRPrepareWorld();
    if(!CaptureWaterScene())return;
    history=SSREnabled()&&g_ssr_history;
    ((getint_t)sys_glGetIntegerv)(0x0BA2,vp);
    sys_qglActiveTexture(GL_TEXTURE2);((getint_t)sys_glGetIntegerv)(0x8069,&g_water_old2);((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,g_water_scene);
    sys_qglActiveTexture(GL_TEXTURE3);((getint_t)sys_glGetIntegerv)(0x8069,&g_water_old3);if(history)((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,g_ssr_color);
    sys_qglActiveTexture(GL_TEXTURE4);((getint_t)sys_glGetIntegerv)(0x8069,&g_water_old4);if(history)((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,g_ssr_depth);
    sys_qglActiveTexture(g_active_unit);
    if(((unsigned char (APIENTRY *)(GLenum))sys_glIsEnabled)(0x0B60)){((getint_t)sys_glGetIntegerv)(0x0B65,&fog);fogmode=(fog==0x2601)?1:((fog==0x0800)?2:3);}
    qglUseProgram(g_water_program);
    qglUniform1i(qglGetUniformLocation(g_water_program,"diffuseMap"),0);qglUniform1i(qglGetUniformLocation(g_water_program,"sceneMap"),2);
    qglUniform1i(qglGetUniformLocation(g_water_program,"historyColor"),3);qglUniform1i(qglGetUniformLocation(g_water_program,"historyDepth"),4);
    qglUniform1f(qglGetUniformLocation(g_water_program,"historyValid"),history?1.0f:0.0f);qglUniform1f(qglGetUniformLocation(g_water_program,"waterTime"),(float)(GetTickCount()%3600000)*.001f);
    qglUniform1f(qglGetUniformLocation(g_water_program,"fogMode"),(float)fogmode);
    { char debug[12]; float d=0.0f; if(GetEnvironmentVariableA("ARKA_WATER_DEBUG",debug,sizeof(debug))) d=(float)atof(debug); qglUniform1f(qglGetUniformLocation(g_water_program,"debugMode"),d); }
    /* vec4 is supplied as two vec3 uniforms to avoid requiring an extra GL entry point. */
    qglUniform3f(qglGetUniformLocation(g_water_program,"screenOrigin"),(float)vp[0],(float)vp[1],0);
    qglUniform3f(qglGetUniformLocation(g_water_program,"screenSize"),(float)vp[2],(float)vp[3],0);
    qglUniformMatrix4fv(qglGetUniformLocation(g_water_program,"invView"),1,0,g_ssr_inv_view);
    qglUniformMatrix4fv(qglGetUniformLocation(g_water_program,"prevView"),1,0,g_ssr_prev_view);
    qglUniformMatrix4fv(qglGetUniformLocation(g_water_program,"prevProj"),1,0,g_ssr_prev_proj);
    qglUniformMatrix4fv(qglGetUniformLocation(g_water_program,"prevInvProj"),1,0,g_ssr_prev_inv_proj);
    g_water_active=1;
    {static int logged=0;if(!logged){LogMsg("[WATER] Drawing dedicated water surface\n");logged=1;}}
}
static void EndWaterProgram(void) {
    typedef void (APIENTRY *bind_t)(GLenum,GLuint);if(!g_water_active)return;
    qglUseProgram(0);sys_qglActiveTexture(GL_TEXTURE2);((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)g_water_old2);
    sys_qglActiveTexture(GL_TEXTURE3);((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)g_water_old3);
    sys_qglActiveTexture(GL_TEXTURE4);((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)g_water_old4);
    sys_qglActiveTexture(g_active_unit);g_water_active=0;
}
/* Write a per-crash report without replacing or truncating prior reports. */
typedef BOOL (WINAPI *arka_minidump_fn)(HANDLE,DWORD,HANDLE,MINIDUMP_TYPE,PMINIDUMP_EXCEPTION_INFORMATION,PMINIDUMP_USER_STREAM_INFORMATION,PMINIDUMP_CALLBACK_INFORMATION);
static arka_minidump_fn g_dump_writer=NULL;
static LPTOP_LEVEL_EXCEPTION_FILTER g_previous_filter=NULL;
static LONG WINAPI ArkaCrashFilter(EXCEPTION_POINTERS *ep) {
    char path[MAX_PATH], module[MAX_PATH]="unknown"; SYSTEMTIME st; MEMORY_BASIC_INFORMATION mbi;
    DWORD wrote; HANDLE f; HMODULE owner=NULL; uintptr_t address=0; DWORD code=0;
    GetLocalTime(&st);
    if(ep && ep->ExceptionRecord) { address=(uintptr_t)ep->ExceptionRecord->ExceptionAddress; code=ep->ExceptionRecord->ExceptionCode; }
    if(address && VirtualQuery((void*)address,&mbi,sizeof(mbi))) { owner=(HMODULE)mbi.AllocationBase; GetModuleFileNameA(owner,module,sizeof(module)); }
    CreateDirectoryA("crash_logs",NULL);
    snprintf(path,sizeof(path),"crash_logs/crash_%04u%02u%02u_%02u%02u%02u_%lu.txt",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,(unsigned long)GetCurrentProcessId());
    f=CreateFileA(path,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f!=INVALID_HANDLE_VALUE) {
        char text[1536]; int n=snprintf(text,sizeof(text),"time=%04u-%02u-%02u %02u:%02u:%02u local\r\ncode=0x%08lx\r\naddress=0x%08lx\r\nmodule=%s\r\nmodule_base=0x%08lx\r\nmodule_offset=0x%08lx\r\nthread=%lu\r\n",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,(unsigned long)code,(unsigned long)address,module,(unsigned long)(uintptr_t)owner,(unsigned long)(owner?address-(uintptr_t)owner:0),(unsigned long)GetCurrentThreadId());
        if(n>0) WriteFile(f,text,(DWORD)(n<(int)sizeof(text)?n:(int)sizeof(text)-1),&wrote,NULL); CloseHandle(f);
    }
    if(g_dump_writer && ep) {
        MINIDUMP_EXCEPTION_INFORMATION info; info.ThreadId=GetCurrentThreadId(); info.ExceptionPointers=ep; info.ClientPointers=FALSE;
        snprintf(path,sizeof(path),"crash_logs/crash_%04u%02u%02u_%02u%02u%02u_%lu.dmp",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,(unsigned long)GetCurrentProcessId());
        f=CreateFileA(path,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(f!=INVALID_HANDLE_VALUE) { g_dump_writer(GetCurrentProcess(),GetCurrentProcessId(),f,MiniDumpNormal,&info,NULL,NULL); CloseHandle(f); }
    }
    if(g_previous_filter && g_previous_filter!=ArkaCrashFilter) return g_previous_filter(ep);
    return EXCEPTION_CONTINUE_SEARCH;
}
static void ArkaInstallCrashLogger(void) {
    static int installed=0; HMODULE dbg;
    if(installed) return; installed=1;
    CreateDirectoryA("crash_logs",NULL);
    dbg=LoadLibraryA("dbghelp.dll"); if(dbg) g_dump_writer=(arka_minidump_fn)GetProcAddress(dbg,"MiniDumpWriteDump");
    g_previous_filter=SetUnhandledExceptionFilter(ArkaCrashFilter);
    LogMsg("[CRASH LOG] Enabled: crash_logs (minidump %s)\n",g_dump_writer?"available":"unavailable");
}
BOOL WINAPI hook_wglMakeCurrent(HDC hdc, HGLRC hglrc) {
    typedef BOOL (WINAPI *wglMakeCurrent_t)(HDC, HGLRC);
    BOOL res = ((wglMakeCurrent_t)sys_wglMakeCurrent)(hdc, hglrc);
    if (res && hglrc) {
        ArkaInstallCrashLogger();
        if (g_wrapper_context != hglrc) {
            g_wrapper_context=hglrc;
            g_normal_program=0; g_default_normal_tex=0; g_actor_program=0; g_actor_shader_active=FALSE; memset(g_actor_tex_class,0,sizeof(g_actor_tex_class));
            g_water_program=0;g_water_scene=0;g_water_width=g_water_height=g_water_captured=g_water_active=0;memset(g_water_tex_class,0,sizeof(g_water_tex_class));
            g_ssr_color=0; g_ssr_depth=0; g_ssr_width=0; g_ssr_height=0; g_dof_program=0; g_dof_strength=0; g_dof_focus_start=80.0f; g_dof_last_time=0;
            g_ssr_history=0; g_ssr_frame_world=0; g_ssr_mode=-1; g_ssr_bound=0;
            g_shader_active=FALSE; g_current_tex0=0; g_current_tex1=0; g_active_unit=GL_TEXTURE0; g_unit1_enabled=FALSE;
            memset(g_normal_map_for_tex,0,sizeof(g_normal_map_for_tex));
            memset(g_checked_for_tex,0,sizeof(g_checked_for_tex));
            memset(g_has_wetmask,0,sizeof(g_has_wetmask));
            memset(g_is_floor_for_tex,0,sizeof(g_is_floor_for_tex));
            memset(g_is_metal_for_tex,0,sizeof(g_is_metal_for_tex));
            g_wet_updated=0; ResetWetTransitions(); g_ssr_captured_this_frame=0;
        }
        typedef PROC (WINAPI *wglGetProcAddress_t)(LPCSTR);
        wglGetProcAddress_t getProc = (wglGetProcAddress_t)sys_wglGetProcAddress;
        
        sys_qglActiveTexture = (PFNGLACTIVETEXTUREPROC)getProc("glActiveTextureARB");
        if (!sys_qglActiveTexture) sys_qglActiveTexture = (PFNGLACTIVETEXTUREPROC)getProc("glActiveTexture");
        qglCreateShader = (PFNGLCREATESHADERPROC)getProc("glCreateShader");
        qglShaderSource = (PFNGLSHADERSOURCEPROC)getProc("glShaderSource");
        qglCompileShader = (PFNGLCOMPILESHADERPROC)getProc("glCompileShader");
        qglGetShaderiv = (PFNGLGETSHADERIVPROC)getProc("glGetShaderiv");
        qglGetShaderInfoLog = (PFNGLGETSHADERINFOLOGPROC)getProc("glGetShaderInfoLog");
        qglCreateProgram = (PFNGLCREATEPROGRAMPROC)getProc("glCreateProgram");
        qglAttachShader = (PFNGLATTACHSHADERPROC)getProc("glAttachShader");
        qglLinkProgram = (PFNGLLINKPROGRAMPROC)getProc("glLinkProgram");
        qglGetProgramiv = (PFNGLGETPROGRAMIVPROC)getProc("glGetProgramiv");
        qglGetProgramInfoLog = (PFNGLGETPROGRAMINFOLOGPROC)getProc("glGetProgramInfoLog");
        qglUseProgram = (PFNGLUSEPROGRAMPROC)getProc("glUseProgram");
        qglGetUniformLocation = (PFNGLGETUNIFORMLOCATIONPROC)getProc("glGetUniformLocation");
        qglUniform1i = (PFNGLUNIFORM1IPROC)getProc("glUniform1i");
        qglUniform1f = (PFNGLUNIFORM1FPROC)getProc("glUniform1f");
        qglUniform3f = (PFNGLUNIFORM3FPROC)getProc("glUniform3f");
        qglUniformMatrix4fv = (PFNGLUNIFORMMATRIX4FVPROC)getProc("glUniformMatrix4fv");
        
        InitGLSLPipeline();
        InitActorProgram();
        InitWaterProgram();
    }
    return res;
}

BOOL WINAPI hook_wglDeleteContext(HGLRC hglrc) {
    typedef BOOL (WINAPI *wglDeleteContext_t)(HGLRC);
    BOOL result=((wglDeleteContext_t)sys_wglDeleteContext)(hglrc);
    if(result && hglrc==g_wrapper_context) g_wrapper_context=NULL;
    return result;
}

static void SaveScreenshotBMP(const char *path, int w, int h, unsigned char *rgba) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    unsigned char header[54] = {
        'B','M', 0,0,0,0, 0,0, 0,0, 54,0,0,0,
        40,0,0,0, 0,0,0,0, 0,0,0,0, 1,0, 24,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0
    };
    int row_stride = (w * 3 + 3) & ~3;
    int data_size = row_stride * h;
    int file_size = 54 + data_size;
    *(int*)(header + 2) = file_size;
    *(int*)(header + 18) = w;
    *(int*)(header + 22) = h;
    *(int*)(header + 34) = data_size;
    fwrite(header, 1, 54, f);
    unsigned char *row = (unsigned char*)calloc(1, row_stride);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            row[x * 3 + 0] = rgba[(y * w + x) * 4 + 2];
            row[x * 3 + 1] = rgba[(y * w + x) * 4 + 1];
            row[x * 3 + 2] = rgba[(y * w + x) * 4 + 0];
        }
        fwrite(row, 1, row_stride, f);
    }
    free(row);
    fclose(f);
    LogMsg("[SCREENSHOT] Saved in-game capture to %s (%dx%d)\n", path, w, h);
}

#include "gamepad.h"
#include "wobble_menu.h"

BOOL WINAPI hook_wglSwapBuffers(HDC hdc) {
    static int s_swap_count = 0;
    s_swap_count++;
    PadFrame(hdc);
    /* Some render paths never switch to an orthographic HUD. */
    if (!g_ssr_captured_this_frame) { SSRCapture(); if (g_ssr_captured_this_frame) { DrawReloadDOF(); DrawAtmosphere(); DrawADSDOF(); } else { g_dof_strength=0; g_dof_last_time=0; g_ads_nocapture_frames++; } }
    g_ssr_captured_this_frame = 0;
    g_water_captured = 0;
    g_wet_updated = 0;
    char capture_dir[MAX_PATH];
    DWORD capture_len=GetEnvironmentVariableA("ARKA_CAPTURE_DIR",capture_dir,sizeof(capture_dir));
    int capture_series = capture_len>0 && capture_len<sizeof(capture_dir);
    if (capture_series && (s_swap_count==100 || s_swap_count==150 || s_swap_count==200 || s_swap_count==300 || s_swap_count==500 || s_swap_count==700 || s_swap_count==900)) {
        typedef void (APIENTRY *glGetIntegerv_t)(GLenum, GLint*);
        typedef void (APIENTRY *glReadPixels_t)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*);
        GLint vp[4] = {0,0,0,0};
        ((glGetIntegerv_t)sys_glGetIntegerv)(0x0BA2, vp);
        int w = vp[2];
        int h = vp[3];
        if (w > 0 && h > 0) {
            unsigned char *pixels = (unsigned char*)malloc(w * h * 4);
            if (pixels) ((glReadPixels_t)sys_glReadPixels)(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
            if (pixels) {
                char path[MAX_PATH]; snprintf(path,sizeof(path),"%s/frame_%04d.bmp",capture_dir,s_swap_count); SaveScreenshotBMP(path,w,h,pixels);
            }
            free(pixels);
        }
    }
    typedef BOOL (WINAPI *wglSwapBuffers_t)(HDC);
    return ((wglSwapBuffers_t)sys_wglSwapBuffers)(hdc);
}


void APIENTRY hook_glActiveTextureARB(GLenum texture) {
    g_active_unit = texture;
    if (sys_qglActiveTexture) {
        sys_qglActiveTexture(texture);
    }
}

void APIENTRY hook_glDeleteTextures(GLsizei n, const GLuint *textures) {
    typedef void (APIENTRY *delete_t)(GLsizei, const GLuint *);
    if (n>0 && textures) {
        GLsizei i;
        for(i=0;i<n;i++) {
            GLuint id=textures[i];
            if(id && id<MAX_TRACKED_TEXTURES) {
                GLuint normal=g_normal_map_for_tex[id];
                g_normal_map_for_tex[id]=0; g_checked_for_tex[id]=0; g_has_wetmask[id]=0; g_is_floor_for_tex[id]=0.0f; g_is_metal_for_tex[id]=0.0f; g_actor_tex_class[id]=0; g_water_tex_class[id]=0;
                if(normal && normal!=id && normal!=g_default_normal_tex && normal!=g_ssr_color && normal!=g_ssr_depth)
                    ((delete_t)sys_glDeleteTextures)(1,&normal);
            }
            if(g_current_tex0==id) g_current_tex0=0;
            if(g_current_tex1==id) g_current_tex1=0;
        }
    }
    ((delete_t)sys_glDeleteTextures)(n,textures);
}

void APIENTRY hook_glBindTexture(GLenum target, GLuint texture) {
    if (target == GL_TEXTURE_2D) {
        if (g_active_unit == GL_TEXTURE0) {
            g_current_tex0 = texture;
        } else if (g_active_unit == GL_TEXTURE1) {
            g_current_tex1 = texture;
        }
    }
    typedef void (APIENTRY *glBindTexture_t)(GLenum, GLuint);
    ((glBindTexture_t)sys_glBindTexture)(target, texture);
}

void APIENTRY hook_glEnable(GLenum cap) {
    if (cap == GL_TEXTURE_2D && g_active_unit == GL_TEXTURE1) {
        g_unit1_enabled = TRUE;
    }
    typedef void (APIENTRY *glEnable_t)(GLenum);
    ((glEnable_t)sys_glEnable)(cap);
}

void APIENTRY hook_glDisable(GLenum cap) {
    if (cap == GL_TEXTURE_2D && g_active_unit == GL_TEXTURE1) {
        g_unit1_enabled = FALSE;
    }
    typedef void (APIENTRY *glDisable_t)(GLenum);
    ((glDisable_t)sys_glDisable)(cap);
}

static int IsArkaWaterTexture(GLuint tex) {
    HMODULE mod; int n,i; kp_image_t *images;
    if(!tex || tex>=MAX_TRACKED_TEXTURES) return 0;
    if(g_water_tex_class[tex]) return g_water_tex_class[tex]==2;
    mod=GetModuleHandleA("ref_gl.dll"); if(!mod) return 0;
    n=*(int*)((uintptr_t)mod+0x1295ec); if(n<=0 || n>4096) return 0;
    images=(kp_image_t*)((uintptr_t)mod+0x10a5e0);
    for(i=0;i<n;i++) if((GLuint)images[i].texnum==tex) {
        g_water_tex_class[tex]=(_stricmp(images[i].name,"textures/common/water_hl_v2.tga")==0 ||
                    _stricmp(images[i].name,"textures/common/water3.tga")==0)?2:1;
        return g_water_tex_class[tex]==2;
    }
    return 0;
}
void APIENTRY hook_glBegin(GLenum mode) {
    static int s_beg_count = 0;
    if (s_beg_count < 30) {
        s_beg_count++;
        LogMsg("[GL_BEGIN %d] mode=0x%X tex0=%u active_unit=0x%X unit1=%d\n", s_beg_count, mode, g_current_tex0, g_active_unit, g_unit1_enabled);
    }
    if (!g_unit1_enabled && (mode==5 || mode==6) && g_actor_program && IsActorTexture(g_current_tex0) && ((unsigned char (APIENTRY *)(GLenum))sys_glIsEnabled)(0x0B71) && !((unsigned char (APIENTRY *)(GLenum))sys_glIsEnabled)(0x0BE2)) {
        int fog=0; GLint foggl=0;
        if (((unsigned char (APIENTRY *)(GLenum))sys_glIsEnabled)(0x0B60)) {
            ((void (APIENTRY *)(GLenum,GLint*))sys_glGetIntegerv)(0x0B65,&foggl);
            fog=(foggl==0x2601)?1:((foggl==0x0800)?2:3);
        }
        qglUseProgram(g_actor_program);
        if(g_actor_diffuse>=0) qglUniform1i(g_actor_diffuse,0);
        if(g_actor_fogmode>=0) qglUniform1i(g_actor_fogmode,fog);
        if(g_actor_flash>=0) qglUniform1f(g_actor_flash,GetFlashlightState()?1.0f:0.0f);
        { static int actor_log=0; if(!actor_log) { LogMsg("[ACTOR GLSL] model lighting active\n"); actor_log=1; } }
        g_actor_shader_active=TRUE;
    }
    if (!g_unit1_enabled && (mode==6 || mode==GL_POLYGON || mode==GL_QUADS) && g_active_unit==GL_TEXTURE0 &&
        ((unsigned char (APIENTRY *)(GLenum))sys_glIsEnabled)(0x0B71) && IsArkaWaterTexture(g_current_tex0)) BeginWaterProgram();

    // Only apply normal mapping to multi-textured world BSP polygons!
    // Never touch 2D HUD, Menus, Sprites, or MDX models without lightmaps!
    if (g_unit1_enabled && (mode == GL_POLYGON || mode == GL_QUADS) && g_normal_program && qglUseProgram) {
        if (!g_wet_updated) LoadWetLights();
        SSRPrepareWorld();
        GLuint norm_id = ResolveNormalMapForTexture(g_current_tex0);
        if (!norm_id) norm_id = g_default_normal_tex;
        if (norm_id) {
            if (sys_qglActiveTexture) {
                sys_qglActiveTexture(GL_TEXTURE2);
                typedef void (APIENTRY *getint_t)(GLenum, GLint*);
                ((getint_t)sys_glGetIntegerv)(0x8069,&g_old_tex2);
                typedef void (APIENTRY *glBindTexture_t)(GLenum, GLuint);
                ((glBindTexture_t)sys_glBindTexture)(GL_TEXTURE_2D, norm_id);
                // Do NOT call glEnable(GL_TEXTURE_2D) on Unit 2!
                // GLSL sampler samples Unit 2 directly without corrupting fixed-function state!
                sys_qglActiveTexture(g_active_unit);
            }
            
            if (SSREnabled() && g_ssr_history) {
                typedef void (APIENTRY *bind_t)(GLenum, GLuint);
                typedef void (APIENTRY *getint_t)(GLenum, GLint*);
                sys_qglActiveTexture(GL_TEXTURE3); ((getint_t)sys_glGetIntegerv)(0x8069,&g_old_tex3); ((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,g_ssr_color);
                sys_qglActiveTexture(GL_TEXTURE4); ((getint_t)sys_glGetIntegerv)(0x8069,&g_old_tex4); ((bind_t)sys_glBindTexture)(GL_TEXTURE_2D,g_ssr_depth);
                g_ssr_bound=1;
                sys_qglActiveTexture(g_active_unit);
            }
            qglUseProgram(g_normal_program);
            if (loc_ssr_color>=0) qglUniform1i(loc_ssr_color,3);
            if (loc_ssr_depth>=0) qglUniform1i(loc_ssr_depth,4);
            if (loc_ssr_enabled>=0) qglUniform1f(loc_ssr_enabled,(SSREnabled() && g_ssr_history)?1.0f:0.0f);
            if (loc_ssr_size>=0) qglUniform3f(loc_ssr_size,(float)g_ssr_width,(float)g_ssr_height,0.0f);
            if (loc_ssr_prev_view>=0 && qglUniformMatrix4fv) qglUniformMatrix4fv(loc_ssr_prev_view,1,0,g_ssr_prev_view);
            if (loc_ssr_prev_proj>=0) qglUniformMatrix4fv(loc_ssr_prev_proj,1,0,g_ssr_prev_proj);
            if (loc_ssr_prev_inv_proj>=0) qglUniformMatrix4fv(loc_ssr_prev_inv_proj,1,0,g_ssr_prev_inv_proj);
            if (loc_ssr_inv_view>=0 && qglUniformMatrix4fv) qglUniformMatrix4fv(loc_ssr_inv_view,1,0,g_ssr_inv_view);
            if (!g_wet_updated) UpdateWetLights();
            if (loc_flashlight>=0) qglUniform1f(loc_flashlight, GetFlashlightState() ? 1.0f : 0.0f);
            if (loc_diffuse >= 0) qglUniform1i(loc_diffuse, 0);
            if (loc_lightmap >= 0) qglUniform1i(loc_lightmap, 1);
            if (loc_normalmap >= 0) qglUniform1i(loc_normalmap, 2);
            if (loc_wetmask >= 0) qglUniform1f(loc_wetmask,(g_current_tex0 < MAX_TRACKED_TEXTURES && g_has_wetmask[g_current_tex0]) ? 1.0f : 0.0f);
            if (loc_normal_scale >= 0) qglUniform1f(loc_normal_scale, 1.4f);
            if (loc_lightdir >= 0) qglUniform3f(loc_lightdir, 0.408f, 0.408f, 0.816f);
            if (loc_is_metal >= 0) qglUniform1f(loc_is_metal, (g_current_tex0 < MAX_TRACKED_TEXTURES) ? g_is_metal_for_tex[g_current_tex0] : 0.0f);
            if (loc_is_floor >= 0) {
                float is_flr = (g_current_tex0 < MAX_TRACKED_TEXTURES) ? g_is_floor_for_tex[g_current_tex0] : 0.0f;
                qglUniform1f(loc_is_floor, is_flr);
            }
            
            static int s_mat_logged = 0;
            if (s_mat_logged < 5) {
                s_mat_logged++;
                float m[16];
                typedef void (APIENTRY *glGetFloatv_t)(GLenum, GLfloat*);
                ((glGetFloatv_t)sys_glGetFloatv)(0x0BA6, m);
                LogMsg("[MAT %d] tex=%u m0-2=%.2f,%.2f,%.2f m4-6=%.2f,%.2f,%.2f m8-10=%.2f,%.2f,%.2f\n",
                       s_mat_logged, g_current_tex0,
                       m[0], m[1], m[2], m[4], m[5], m[6], m[8], m[9], m[10]);
            }
            g_shader_active = TRUE;
        }
    }
    
    typedef void (APIENTRY *glBegin_t)(GLenum);
    ((glBegin_t)sys_glBegin)(mode);
}

void APIENTRY hook_glEnd(void) {
    typedef void (APIENTRY *glEnd_t)(void);
    ((glEnd_t)sys_glEnd)();
    
    if (g_water_active) EndWaterProgram();
    if (g_actor_shader_active) { qglUseProgram(0); g_actor_shader_active=FALSE; }
    if (g_shader_active) {
        if (qglUseProgram) {
            qglUseProgram(0);
        }
        if (sys_qglActiveTexture) {
            sys_qglActiveTexture(GL_TEXTURE2);
            typedef void (APIENTRY *glBindTexture_t)(GLenum, GLuint);
            ((glBindTexture_t)sys_glBindTexture)(GL_TEXTURE_2D, (GLuint)g_old_tex2);
            if(g_ssr_bound) {
                sys_qglActiveTexture(GL_TEXTURE3); ((glBindTexture_t)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)g_old_tex3);
                sys_qglActiveTexture(GL_TEXTURE4); ((glBindTexture_t)sys_glBindTexture)(GL_TEXTURE_2D,(GLuint)g_old_tex4);
                g_ssr_bound=0;
            }
            sys_qglActiveTexture(g_active_unit);
        }
        g_shader_active = FALSE;
    }
}

/* Naked assembly pass-through forwarders */

__attribute__((naked)) void wrap_GlmfBeginGlsBlock(void) {
    __asm__ __volatile__("jmp *sys_GlmfBeginGlsBlock");
}
__attribute__((naked)) void wrap_GlmfCloseMetaFile(void) {
    __asm__ __volatile__("jmp *sys_GlmfCloseMetaFile");
}
__attribute__((naked)) void wrap_GlmfEndGlsBlock(void) {
    __asm__ __volatile__("jmp *sys_GlmfEndGlsBlock");
}
__attribute__((naked)) void wrap_GlmfEndPlayback(void) {
    __asm__ __volatile__("jmp *sys_GlmfEndPlayback");
}
__attribute__((naked)) void wrap_GlmfInitPlayback(void) {
    __asm__ __volatile__("jmp *sys_GlmfInitPlayback");
}
__attribute__((naked)) void wrap_GlmfPlayGlsRecord(void) {
    __asm__ __volatile__("jmp *sys_GlmfPlayGlsRecord");
}
__attribute__((naked)) void wrap_glAccum(void) {
    __asm__ __volatile__("jmp *sys_glAccum");
}
__attribute__((naked)) void wrap_glAlphaFunc(void) {
    __asm__ __volatile__("jmp *sys_glAlphaFunc");
}
__attribute__((naked)) void wrap_glAreTexturesResident(void) {
    __asm__ __volatile__("jmp *sys_glAreTexturesResident");
}
__attribute__((naked)) void wrap_glArrayElement(void) {
    __asm__ __volatile__("jmp *sys_glArrayElement");
}
__attribute__((naked)) void wrap_glBitmap(void) {
    __asm__ __volatile__("jmp *sys_glBitmap");
}
__attribute__((naked)) void wrap_glBlendFunc(void) {
    __asm__ __volatile__("jmp *sys_glBlendFunc");
}
__attribute__((naked)) void wrap_glCallList(void) {
    __asm__ __volatile__("jmp *sys_glCallList");
}
__attribute__((naked)) void wrap_glCallLists(void) {
    __asm__ __volatile__("jmp *sys_glCallLists");
}
__attribute__((naked)) void wrap_glClear(void) {
    __asm__ __volatile__("jmp *sys_glClear");
}
__attribute__((naked)) void wrap_glClearAccum(void) {
    __asm__ __volatile__("jmp *sys_glClearAccum");
}
__attribute__((naked)) void wrap_glClearColor(void) {
    __asm__ __volatile__("jmp *sys_glClearColor");
}
__attribute__((naked)) void wrap_glClearDepth(void) {
    __asm__ __volatile__("jmp *sys_glClearDepth");
}
__attribute__((naked)) void wrap_glClearIndex(void) {
    __asm__ __volatile__("jmp *sys_glClearIndex");
}
__attribute__((naked)) void wrap_glClearStencil(void) {
    __asm__ __volatile__("jmp *sys_glClearStencil");
}
__attribute__((naked)) void wrap_glClipPlane(void) {
    __asm__ __volatile__("jmp *sys_glClipPlane");
}
__attribute__((naked)) void wrap_glColor3b(void) {
    __asm__ __volatile__("jmp *sys_glColor3b");
}
__attribute__((naked)) void wrap_glColor3bv(void) {
    __asm__ __volatile__("jmp *sys_glColor3bv");
}
__attribute__((naked)) void wrap_glColor3d(void) {
    __asm__ __volatile__("jmp *sys_glColor3d");
}
__attribute__((naked)) void wrap_glColor3dv(void) {
    __asm__ __volatile__("jmp *sys_glColor3dv");
}
__attribute__((naked)) void wrap_glColor3f(void) {
    __asm__ __volatile__("jmp *sys_glColor3f");
}
__attribute__((naked)) void wrap_glColor3fv(void) {
    __asm__ __volatile__("jmp *sys_glColor3fv");
}
__attribute__((naked)) void wrap_glColor3i(void) {
    __asm__ __volatile__("jmp *sys_glColor3i");
}
__attribute__((naked)) void wrap_glColor3iv(void) {
    __asm__ __volatile__("jmp *sys_glColor3iv");
}
__attribute__((naked)) void wrap_glColor3s(void) {
    __asm__ __volatile__("jmp *sys_glColor3s");
}
__attribute__((naked)) void wrap_glColor3sv(void) {
    __asm__ __volatile__("jmp *sys_glColor3sv");
}
__attribute__((naked)) void wrap_glColor3ub(void) {
    __asm__ __volatile__("jmp *sys_glColor3ub");
}
__attribute__((naked)) void wrap_glColor3ubv(void) {
    __asm__ __volatile__("jmp *sys_glColor3ubv");
}
__attribute__((naked)) void wrap_glColor3ui(void) {
    __asm__ __volatile__("jmp *sys_glColor3ui");
}
__attribute__((naked)) void wrap_glColor3uiv(void) {
    __asm__ __volatile__("jmp *sys_glColor3uiv");
}
__attribute__((naked)) void wrap_glColor3us(void) {
    __asm__ __volatile__("jmp *sys_glColor3us");
}
__attribute__((naked)) void wrap_glColor3usv(void) {
    __asm__ __volatile__("jmp *sys_glColor3usv");
}
__attribute__((naked)) void wrap_glColor4b(void) {
    __asm__ __volatile__("jmp *sys_glColor4b");
}
__attribute__((naked)) void wrap_glColor4bv(void) {
    __asm__ __volatile__("jmp *sys_glColor4bv");
}
__attribute__((naked)) void wrap_glColor4d(void) {
    __asm__ __volatile__("jmp *sys_glColor4d");
}
__attribute__((naked)) void wrap_glColor4dv(void) {
    __asm__ __volatile__("jmp *sys_glColor4dv");
}
__attribute__((naked)) void wrap_glColor4f(void) {
    __asm__ __volatile__("jmp *sys_glColor4f");
}
__attribute__((naked)) void wrap_glColor4fv(void) {
    __asm__ __volatile__("jmp *sys_glColor4fv");
}
__attribute__((naked)) void wrap_glColor4i(void) {
    __asm__ __volatile__("jmp *sys_glColor4i");
}
__attribute__((naked)) void wrap_glColor4iv(void) {
    __asm__ __volatile__("jmp *sys_glColor4iv");
}
__attribute__((naked)) void wrap_glColor4s(void) {
    __asm__ __volatile__("jmp *sys_glColor4s");
}
__attribute__((naked)) void wrap_glColor4sv(void) {
    __asm__ __volatile__("jmp *sys_glColor4sv");
}
__attribute__((naked)) void wrap_glColor4ub(void) {
    __asm__ __volatile__("jmp *sys_glColor4ub");
}
__attribute__((naked)) void wrap_glColor4ubv(void) {
    __asm__ __volatile__("jmp *sys_glColor4ubv");
}
__attribute__((naked)) void wrap_glColor4ui(void) {
    __asm__ __volatile__("jmp *sys_glColor4ui");
}
__attribute__((naked)) void wrap_glColor4uiv(void) {
    __asm__ __volatile__("jmp *sys_glColor4uiv");
}
__attribute__((naked)) void wrap_glColor4us(void) {
    __asm__ __volatile__("jmp *sys_glColor4us");
}
__attribute__((naked)) void wrap_glColor4usv(void) {
    __asm__ __volatile__("jmp *sys_glColor4usv");
}
__attribute__((naked)) void wrap_glColorMask(void) {
    __asm__ __volatile__("jmp *sys_glColorMask");
}
__attribute__((naked)) void wrap_glColorMaterial(void) {
    __asm__ __volatile__("jmp *sys_glColorMaterial");
}
__attribute__((naked)) void wrap_glColorPointer(void) {
    __asm__ __volatile__("jmp *sys_glColorPointer");
}
__attribute__((naked)) void wrap_glCopyPixels(void) {
    __asm__ __volatile__("jmp *sys_glCopyPixels");
}
__attribute__((naked)) void wrap_glCopyTexImage1D(void) {
    __asm__ __volatile__("jmp *sys_glCopyTexImage1D");
}
__attribute__((naked)) void wrap_glCopyTexImage2D(void) {
    __asm__ __volatile__("jmp *sys_glCopyTexImage2D");
}
__attribute__((naked)) void wrap_glCopyTexSubImage1D(void) {
    __asm__ __volatile__("jmp *sys_glCopyTexSubImage1D");
}
__attribute__((naked)) void wrap_glCopyTexSubImage2D(void) {
    __asm__ __volatile__("jmp *sys_glCopyTexSubImage2D");
}
__attribute__((naked)) void wrap_glCullFace(void) {
    __asm__ __volatile__("jmp *sys_glCullFace");
}
__attribute__((naked)) void wrap_glDebugEntry(void) {
    __asm__ __volatile__("jmp *sys_glDebugEntry");
}
__attribute__((naked)) void wrap_glDeleteLists(void) {
    __asm__ __volatile__("jmp *sys_glDeleteLists");
}
__attribute__((naked)) void wrap_glDeleteTextures(void) {
    __asm__ __volatile__("jmp *sys_glDeleteTextures");
}
__attribute__((naked)) void wrap_glDepthFunc(void) {
    __asm__ __volatile__("jmp *sys_glDepthFunc");
}
__attribute__((naked)) void wrap_glDepthMask(void) {
    __asm__ __volatile__("jmp *sys_glDepthMask");
}
/* ref_gl draws the first-person weapon with a compressed depth range
   (Quake II style 0..0.3). Remember it so the ADS pass can find weapon pixels. */
static float g_weapon_depth_far = 0.3f;
void APIENTRY wrap_glDepthRange(double znear, double zfar) {
    if (znear < 0.001 && zfar > 0.05 && zfar < 0.95) {
        static int logged = 0;
        g_weapon_depth_far = (float)zfar;
        if (!logged) { LogMsg("[ADS DOF] Weapon depth range detected: %.3f..%.3f\n", znear, zfar); logged = 1; }
        /* The world camera matrices are still current here (set before the
           weapon's own transform). Some views draw no lightmapped surface,
           so this keeps the frame capture alive whenever the weapon is drawn. */
        if (!g_ssr_frame_world && !g_ssr_captured_this_frame && sys_glGetFloatv) { SSRPrepareWorld(); g_ads_weapon_prepared_frames++; }
    }
    ((void (APIENTRY *)(double, double))sys_glDepthRange)(znear, zfar);
}
__attribute__((naked)) void wrap_glDisableClientState(void) {
    __asm__ __volatile__("jmp *sys_glDisableClientState");
}
__attribute__((naked)) void wrap_glDrawArrays(void) {
    __asm__ __volatile__("jmp *sys_glDrawArrays");
}
__attribute__((naked)) void wrap_glDrawBuffer(void) {
    __asm__ __volatile__("jmp *sys_glDrawBuffer");
}
__attribute__((naked)) void wrap_glDrawElements(void) {
    __asm__ __volatile__("jmp *sys_glDrawElements");
}
__attribute__((naked)) void wrap_glDrawPixels(void) {
    __asm__ __volatile__("jmp *sys_glDrawPixels");
}
__attribute__((naked)) void wrap_glEdgeFlag(void) {
    __asm__ __volatile__("jmp *sys_glEdgeFlag");
}
__attribute__((naked)) void wrap_glEdgeFlagPointer(void) {
    __asm__ __volatile__("jmp *sys_glEdgeFlagPointer");
}
__attribute__((naked)) void wrap_glEdgeFlagv(void) {
    __asm__ __volatile__("jmp *sys_glEdgeFlagv");
}
__attribute__((naked)) void wrap_glEnableClientState(void) {
    __asm__ __volatile__("jmp *sys_glEnableClientState");
}
__attribute__((naked)) void wrap_glEndList(void) {
    __asm__ __volatile__("jmp *sys_glEndList");
}
__attribute__((naked)) void wrap_glEvalCoord1d(void) {
    __asm__ __volatile__("jmp *sys_glEvalCoord1d");
}
__attribute__((naked)) void wrap_glEvalCoord1dv(void) {
    __asm__ __volatile__("jmp *sys_glEvalCoord1dv");
}
__attribute__((naked)) void wrap_glEvalCoord1f(void) {
    __asm__ __volatile__("jmp *sys_glEvalCoord1f");
}
__attribute__((naked)) void wrap_glEvalCoord1fv(void) {
    __asm__ __volatile__("jmp *sys_glEvalCoord1fv");
}
__attribute__((naked)) void wrap_glEvalCoord2d(void) {
    __asm__ __volatile__("jmp *sys_glEvalCoord2d");
}
__attribute__((naked)) void wrap_glEvalCoord2dv(void) {
    __asm__ __volatile__("jmp *sys_glEvalCoord2dv");
}
__attribute__((naked)) void wrap_glEvalCoord2f(void) {
    __asm__ __volatile__("jmp *sys_glEvalCoord2f");
}
__attribute__((naked)) void wrap_glEvalCoord2fv(void) {
    __asm__ __volatile__("jmp *sys_glEvalCoord2fv");
}
__attribute__((naked)) void wrap_glEvalMesh1(void) {
    __asm__ __volatile__("jmp *sys_glEvalMesh1");
}
__attribute__((naked)) void wrap_glEvalMesh2(void) {
    __asm__ __volatile__("jmp *sys_glEvalMesh2");
}
__attribute__((naked)) void wrap_glEvalPoint1(void) {
    __asm__ __volatile__("jmp *sys_glEvalPoint1");
}
__attribute__((naked)) void wrap_glEvalPoint2(void) {
    __asm__ __volatile__("jmp *sys_glEvalPoint2");
}
__attribute__((naked)) void wrap_glFeedbackBuffer(void) {
    __asm__ __volatile__("jmp *sys_glFeedbackBuffer");
}
__attribute__((naked)) void wrap_glFinish(void) {
    __asm__ __volatile__("jmp *sys_glFinish");
}
__attribute__((naked)) void wrap_glFlush(void) {
    __asm__ __volatile__("jmp *sys_glFlush");
}
__attribute__((naked)) void wrap_glFogf(void) {
    __asm__ __volatile__("jmp *sys_glFogf");
}
__attribute__((naked)) void wrap_glFogfv(void) {
    __asm__ __volatile__("jmp *sys_glFogfv");
}
__attribute__((naked)) void wrap_glFogi(void) {
    __asm__ __volatile__("jmp *sys_glFogi");
}
__attribute__((naked)) void wrap_glFogiv(void) {
    __asm__ __volatile__("jmp *sys_glFogiv");
}
__attribute__((naked)) void wrap_glFrontFace(void) {
    __asm__ __volatile__("jmp *sys_glFrontFace");
}
__attribute__((naked)) void wrap_glFrustum(void) {
    __asm__ __volatile__("jmp *sys_glFrustum");
}
__attribute__((naked)) void wrap_glGenLists(void) {
    __asm__ __volatile__("jmp *sys_glGenLists");
}
__attribute__((naked)) void wrap_glGenTextures(void) {
    __asm__ __volatile__("jmp *sys_glGenTextures");
}
__attribute__((naked)) void wrap_glGetBooleanv(void) {
    __asm__ __volatile__("jmp *sys_glGetBooleanv");
}
__attribute__((naked)) void wrap_glGetClipPlane(void) {
    __asm__ __volatile__("jmp *sys_glGetClipPlane");
}
__attribute__((naked)) void wrap_glGetDoublev(void) {
    __asm__ __volatile__("jmp *sys_glGetDoublev");
}
__attribute__((naked)) void wrap_glGetError(void) {
    __asm__ __volatile__("jmp *sys_glGetError");
}
__attribute__((naked)) void wrap_glGetFloatv(void) {
    __asm__ __volatile__("jmp *sys_glGetFloatv");
}
__attribute__((naked)) void wrap_glGetIntegerv(void) {
    __asm__ __volatile__("jmp *sys_glGetIntegerv");
}
__attribute__((naked)) void wrap_glGetLightfv(void) {
    __asm__ __volatile__("jmp *sys_glGetLightfv");
}
__attribute__((naked)) void wrap_glGetLightiv(void) {
    __asm__ __volatile__("jmp *sys_glGetLightiv");
}
__attribute__((naked)) void wrap_glGetMapdv(void) {
    __asm__ __volatile__("jmp *sys_glGetMapdv");
}
__attribute__((naked)) void wrap_glGetMapfv(void) {
    __asm__ __volatile__("jmp *sys_glGetMapfv");
}
__attribute__((naked)) void wrap_glGetMapiv(void) {
    __asm__ __volatile__("jmp *sys_glGetMapiv");
}
__attribute__((naked)) void wrap_glGetMaterialfv(void) {
    __asm__ __volatile__("jmp *sys_glGetMaterialfv");
}
__attribute__((naked)) void wrap_glGetMaterialiv(void) {
    __asm__ __volatile__("jmp *sys_glGetMaterialiv");
}
__attribute__((naked)) void wrap_glGetPixelMapfv(void) {
    __asm__ __volatile__("jmp *sys_glGetPixelMapfv");
}
__attribute__((naked)) void wrap_glGetPixelMapuiv(void) {
    __asm__ __volatile__("jmp *sys_glGetPixelMapuiv");
}
__attribute__((naked)) void wrap_glGetPixelMapusv(void) {
    __asm__ __volatile__("jmp *sys_glGetPixelMapusv");
}
__attribute__((naked)) void wrap_glGetPointerv(void) {
    __asm__ __volatile__("jmp *sys_glGetPointerv");
}
__attribute__((naked)) void wrap_glGetPolygonStipple(void) {
    __asm__ __volatile__("jmp *sys_glGetPolygonStipple");
}
__attribute__((naked)) void wrap_glGetString(void) {
    __asm__ __volatile__("jmp *sys_glGetString");
}
__attribute__((naked)) void wrap_glGetTexEnvfv(void) {
    __asm__ __volatile__("jmp *sys_glGetTexEnvfv");
}
__attribute__((naked)) void wrap_glGetTexEnviv(void) {
    __asm__ __volatile__("jmp *sys_glGetTexEnviv");
}
__attribute__((naked)) void wrap_glGetTexGendv(void) {
    __asm__ __volatile__("jmp *sys_glGetTexGendv");
}
__attribute__((naked)) void wrap_glGetTexGenfv(void) {
    __asm__ __volatile__("jmp *sys_glGetTexGenfv");
}
__attribute__((naked)) void wrap_glGetTexGeniv(void) {
    __asm__ __volatile__("jmp *sys_glGetTexGeniv");
}
__attribute__((naked)) void wrap_glGetTexImage(void) {
    __asm__ __volatile__("jmp *sys_glGetTexImage");
}
__attribute__((naked)) void wrap_glGetTexLevelParameterfv(void) {
    __asm__ __volatile__("jmp *sys_glGetTexLevelParameterfv");
}
__attribute__((naked)) void wrap_glGetTexLevelParameteriv(void) {
    __asm__ __volatile__("jmp *sys_glGetTexLevelParameteriv");
}
__attribute__((naked)) void wrap_glGetTexParameterfv(void) {
    __asm__ __volatile__("jmp *sys_glGetTexParameterfv");
}
__attribute__((naked)) void wrap_glGetTexParameteriv(void) {
    __asm__ __volatile__("jmp *sys_glGetTexParameteriv");
}
__attribute__((naked)) void wrap_glHint(void) {
    __asm__ __volatile__("jmp *sys_glHint");
}
__attribute__((naked)) void wrap_glIndexMask(void) {
    __asm__ __volatile__("jmp *sys_glIndexMask");
}
__attribute__((naked)) void wrap_glIndexPointer(void) {
    __asm__ __volatile__("jmp *sys_glIndexPointer");
}
__attribute__((naked)) void wrap_glIndexd(void) {
    __asm__ __volatile__("jmp *sys_glIndexd");
}
__attribute__((naked)) void wrap_glIndexdv(void) {
    __asm__ __volatile__("jmp *sys_glIndexdv");
}
__attribute__((naked)) void wrap_glIndexf(void) {
    __asm__ __volatile__("jmp *sys_glIndexf");
}
__attribute__((naked)) void wrap_glIndexfv(void) {
    __asm__ __volatile__("jmp *sys_glIndexfv");
}
__attribute__((naked)) void wrap_glIndexi(void) {
    __asm__ __volatile__("jmp *sys_glIndexi");
}
__attribute__((naked)) void wrap_glIndexiv(void) {
    __asm__ __volatile__("jmp *sys_glIndexiv");
}
__attribute__((naked)) void wrap_glIndexs(void) {
    __asm__ __volatile__("jmp *sys_glIndexs");
}
__attribute__((naked)) void wrap_glIndexsv(void) {
    __asm__ __volatile__("jmp *sys_glIndexsv");
}
__attribute__((naked)) void wrap_glIndexub(void) {
    __asm__ __volatile__("jmp *sys_glIndexub");
}
__attribute__((naked)) void wrap_glIndexubv(void) {
    __asm__ __volatile__("jmp *sys_glIndexubv");
}
__attribute__((naked)) void wrap_glInitNames(void) {
    __asm__ __volatile__("jmp *sys_glInitNames");
}
__attribute__((naked)) void wrap_glInterleavedArrays(void) {
    __asm__ __volatile__("jmp *sys_glInterleavedArrays");
}
__attribute__((naked)) void wrap_glIsEnabled(void) {
    __asm__ __volatile__("jmp *sys_glIsEnabled");
}
__attribute__((naked)) void wrap_glIsList(void) {
    __asm__ __volatile__("jmp *sys_glIsList");
}
__attribute__((naked)) void wrap_glIsTexture(void) {
    __asm__ __volatile__("jmp *sys_glIsTexture");
}
__attribute__((naked)) void wrap_glLightModelf(void) {
    __asm__ __volatile__("jmp *sys_glLightModelf");
}
__attribute__((naked)) void wrap_glLightModelfv(void) {
    __asm__ __volatile__("jmp *sys_glLightModelfv");
}
__attribute__((naked)) void wrap_glLightModeli(void) {
    __asm__ __volatile__("jmp *sys_glLightModeli");
}
__attribute__((naked)) void wrap_glLightModeliv(void) {
    __asm__ __volatile__("jmp *sys_glLightModeliv");
}
__attribute__((naked)) void wrap_glLightf(void) {
    __asm__ __volatile__("jmp *sys_glLightf");
}
__attribute__((naked)) void wrap_glLightfv(void) {
    __asm__ __volatile__("jmp *sys_glLightfv");
}
__attribute__((naked)) void wrap_glLighti(void) {
    __asm__ __volatile__("jmp *sys_glLighti");
}
__attribute__((naked)) void wrap_glLightiv(void) {
    __asm__ __volatile__("jmp *sys_glLightiv");
}
__attribute__((naked)) void wrap_glLineStipple(void) {
    __asm__ __volatile__("jmp *sys_glLineStipple");
}
__attribute__((naked)) void wrap_glLineWidth(void) {
    __asm__ __volatile__("jmp *sys_glLineWidth");
}
__attribute__((naked)) void wrap_glListBase(void) {
    __asm__ __volatile__("jmp *sys_glListBase");
}
__attribute__((naked)) void wrap_glLoadIdentity(void) {
    __asm__ __volatile__("jmp *sys_glLoadIdentity");
}
__attribute__((naked)) void wrap_glLoadMatrixd(void) {
    __asm__ __volatile__("jmp *sys_glLoadMatrixd");
}
__attribute__((naked)) void wrap_glLoadMatrixf(void) {
    __asm__ __volatile__("jmp *sys_glLoadMatrixf");
}
__attribute__((naked)) void wrap_glLoadName(void) {
    __asm__ __volatile__("jmp *sys_glLoadName");
}
__attribute__((naked)) void wrap_glLogicOp(void) {
    __asm__ __volatile__("jmp *sys_glLogicOp");
}
__attribute__((naked)) void wrap_glMap1d(void) {
    __asm__ __volatile__("jmp *sys_glMap1d");
}
__attribute__((naked)) void wrap_glMap1f(void) {
    __asm__ __volatile__("jmp *sys_glMap1f");
}
__attribute__((naked)) void wrap_glMap2d(void) {
    __asm__ __volatile__("jmp *sys_glMap2d");
}
__attribute__((naked)) void wrap_glMap2f(void) {
    __asm__ __volatile__("jmp *sys_glMap2f");
}
__attribute__((naked)) void wrap_glMapGrid1d(void) {
    __asm__ __volatile__("jmp *sys_glMapGrid1d");
}
__attribute__((naked)) void wrap_glMapGrid1f(void) {
    __asm__ __volatile__("jmp *sys_glMapGrid1f");
}
__attribute__((naked)) void wrap_glMapGrid2d(void) {
    __asm__ __volatile__("jmp *sys_glMapGrid2d");
}
__attribute__((naked)) void wrap_glMapGrid2f(void) {
    __asm__ __volatile__("jmp *sys_glMapGrid2f");
}
__attribute__((naked)) void wrap_glMaterialf(void) {
    __asm__ __volatile__("jmp *sys_glMaterialf");
}
__attribute__((naked)) void wrap_glMaterialfv(void) {
    __asm__ __volatile__("jmp *sys_glMaterialfv");
}
__attribute__((naked)) void wrap_glMateriali(void) {
    __asm__ __volatile__("jmp *sys_glMateriali");
}
__attribute__((naked)) void wrap_glMaterialiv(void) {
    __asm__ __volatile__("jmp *sys_glMaterialiv");
}
__attribute__((naked)) void wrap_glMatrixMode(void) {
    __asm__ __volatile__("jmp *sys_glMatrixMode");
}
__attribute__((naked)) void wrap_glMultMatrixd(void) {
    __asm__ __volatile__("jmp *sys_glMultMatrixd");
}
__attribute__((naked)) void wrap_glMultMatrixf(void) {
    __asm__ __volatile__("jmp *sys_glMultMatrixf");
}
__attribute__((naked)) void wrap_glNewList(void) {
    __asm__ __volatile__("jmp *sys_glNewList");
}
__attribute__((naked)) void wrap_glNormal3b(void) {
    __asm__ __volatile__("jmp *sys_glNormal3b");
}
__attribute__((naked)) void wrap_glNormal3bv(void) {
    __asm__ __volatile__("jmp *sys_glNormal3bv");
}
__attribute__((naked)) void wrap_glNormal3d(void) {
    __asm__ __volatile__("jmp *sys_glNormal3d");
}
__attribute__((naked)) void wrap_glNormal3dv(void) {
    __asm__ __volatile__("jmp *sys_glNormal3dv");
}
__attribute__((naked)) void wrap_glNormal3f(void) {
    __asm__ __volatile__("jmp *sys_glNormal3f");
}
__attribute__((naked)) void wrap_glNormal3fv(void) {
    __asm__ __volatile__("jmp *sys_glNormal3fv");
}
__attribute__((naked)) void wrap_glNormal3i(void) {
    __asm__ __volatile__("jmp *sys_glNormal3i");
}
__attribute__((naked)) void wrap_glNormal3iv(void) {
    __asm__ __volatile__("jmp *sys_glNormal3iv");
}
__attribute__((naked)) void wrap_glNormal3s(void) {
    __asm__ __volatile__("jmp *sys_glNormal3s");
}
__attribute__((naked)) void wrap_glNormal3sv(void) {
    __asm__ __volatile__("jmp *sys_glNormal3sv");
}
__attribute__((naked)) void wrap_glNormalPointer(void) {
    __asm__ __volatile__("jmp *sys_glNormalPointer");
}
void APIENTRY wrap_glOrtho(double left, double right, double bottom, double top, double near_val, double far_val) {
    /* The renderer switches to orthographic projection before drawing the HUD.
       Capture here so screen-space reflections cannot sample HUD elements. */
    if (g_ssr_frame_world && !g_ssr_captured_this_frame) {
        static int logged = 0;
        SSRCapture();
        if (g_ssr_captured_this_frame) { DrawReloadDOF(); DrawAtmosphere(); DrawADSDOF(); }
        if (g_ssr_captured_this_frame && !logged) {
            LogMsg("[SSR] Captured world before 2D overlays\n");
            logged = 1;
        }
    }
    ((void (APIENTRY *)(double, double, double, double, double, double))sys_glOrtho)
        (left, right, bottom, top, near_val, far_val);
}
__attribute__((naked)) void wrap_glPassThrough(void) {
    __asm__ __volatile__("jmp *sys_glPassThrough");
}
__attribute__((naked)) void wrap_glPixelMapfv(void) {
    __asm__ __volatile__("jmp *sys_glPixelMapfv");
}
__attribute__((naked)) void wrap_glPixelMapuiv(void) {
    __asm__ __volatile__("jmp *sys_glPixelMapuiv");
}
__attribute__((naked)) void wrap_glPixelMapusv(void) {
    __asm__ __volatile__("jmp *sys_glPixelMapusv");
}
__attribute__((naked)) void wrap_glPixelStoref(void) {
    __asm__ __volatile__("jmp *sys_glPixelStoref");
}
__attribute__((naked)) void wrap_glPixelStorei(void) {
    __asm__ __volatile__("jmp *sys_glPixelStorei");
}
__attribute__((naked)) void wrap_glPixelTransferf(void) {
    __asm__ __volatile__("jmp *sys_glPixelTransferf");
}
__attribute__((naked)) void wrap_glPixelTransferi(void) {
    __asm__ __volatile__("jmp *sys_glPixelTransferi");
}
__attribute__((naked)) void wrap_glPixelZoom(void) {
    __asm__ __volatile__("jmp *sys_glPixelZoom");
}
__attribute__((naked)) void wrap_glPointSize(void) {
    __asm__ __volatile__("jmp *sys_glPointSize");
}
__attribute__((naked)) void wrap_glPolygonMode(void) {
    __asm__ __volatile__("jmp *sys_glPolygonMode");
}
__attribute__((naked)) void wrap_glPolygonOffset(void) {
    __asm__ __volatile__("jmp *sys_glPolygonOffset");
}
__attribute__((naked)) void wrap_glPolygonStipple(void) {
    __asm__ __volatile__("jmp *sys_glPolygonStipple");
}
__attribute__((naked)) void wrap_glPopAttrib(void) {
    __asm__ __volatile__("jmp *sys_glPopAttrib");
}
__attribute__((naked)) void wrap_glPopClientAttrib(void) {
    __asm__ __volatile__("jmp *sys_glPopClientAttrib");
}
__attribute__((naked)) void wrap_glPopMatrix(void) {
    __asm__ __volatile__("jmp *sys_glPopMatrix");
}
__attribute__((naked)) void wrap_glPopName(void) {
    __asm__ __volatile__("jmp *sys_glPopName");
}
__attribute__((naked)) void wrap_glPrioritizeTextures(void) {
    __asm__ __volatile__("jmp *sys_glPrioritizeTextures");
}
__attribute__((naked)) void wrap_glPushAttrib(void) {
    __asm__ __volatile__("jmp *sys_glPushAttrib");
}
__attribute__((naked)) void wrap_glPushClientAttrib(void) {
    __asm__ __volatile__("jmp *sys_glPushClientAttrib");
}
__attribute__((naked)) void wrap_glPushMatrix(void) {
    __asm__ __volatile__("jmp *sys_glPushMatrix");
}
__attribute__((naked)) void wrap_glPushName(void) {
    __asm__ __volatile__("jmp *sys_glPushName");
}
__attribute__((naked)) void wrap_glRasterPos2d(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos2d");
}
__attribute__((naked)) void wrap_glRasterPos2dv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos2dv");
}
__attribute__((naked)) void wrap_glRasterPos2f(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos2f");
}
__attribute__((naked)) void wrap_glRasterPos2fv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos2fv");
}
__attribute__((naked)) void wrap_glRasterPos2i(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos2i");
}
__attribute__((naked)) void wrap_glRasterPos2iv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos2iv");
}
__attribute__((naked)) void wrap_glRasterPos2s(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos2s");
}
__attribute__((naked)) void wrap_glRasterPos2sv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos2sv");
}
__attribute__((naked)) void wrap_glRasterPos3d(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos3d");
}
__attribute__((naked)) void wrap_glRasterPos3dv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos3dv");
}
__attribute__((naked)) void wrap_glRasterPos3f(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos3f");
}
__attribute__((naked)) void wrap_glRasterPos3fv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos3fv");
}
__attribute__((naked)) void wrap_glRasterPos3i(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos3i");
}
__attribute__((naked)) void wrap_glRasterPos3iv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos3iv");
}
__attribute__((naked)) void wrap_glRasterPos3s(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos3s");
}
__attribute__((naked)) void wrap_glRasterPos3sv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos3sv");
}
__attribute__((naked)) void wrap_glRasterPos4d(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos4d");
}
__attribute__((naked)) void wrap_glRasterPos4dv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos4dv");
}
__attribute__((naked)) void wrap_glRasterPos4f(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos4f");
}
__attribute__((naked)) void wrap_glRasterPos4fv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos4fv");
}
__attribute__((naked)) void wrap_glRasterPos4i(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos4i");
}
__attribute__((naked)) void wrap_glRasterPos4iv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos4iv");
}
__attribute__((naked)) void wrap_glRasterPos4s(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos4s");
}
__attribute__((naked)) void wrap_glRasterPos4sv(void) {
    __asm__ __volatile__("jmp *sys_glRasterPos4sv");
}
__attribute__((naked)) void wrap_glReadBuffer(void) {
    __asm__ __volatile__("jmp *sys_glReadBuffer");
}
__attribute__((naked)) void wrap_glReadPixels(void) {
    __asm__ __volatile__("jmp *sys_glReadPixels");
}
__attribute__((naked)) void wrap_glRectd(void) {
    __asm__ __volatile__("jmp *sys_glRectd");
}
__attribute__((naked)) void wrap_glRectdv(void) {
    __asm__ __volatile__("jmp *sys_glRectdv");
}
__attribute__((naked)) void wrap_glRectf(void) {
    __asm__ __volatile__("jmp *sys_glRectf");
}
__attribute__((naked)) void wrap_glRectfv(void) {
    __asm__ __volatile__("jmp *sys_glRectfv");
}
__attribute__((naked)) void wrap_glRecti(void) {
    __asm__ __volatile__("jmp *sys_glRecti");
}
__attribute__((naked)) void wrap_glRectiv(void) {
    __asm__ __volatile__("jmp *sys_glRectiv");
}
__attribute__((naked)) void wrap_glRects(void) {
    __asm__ __volatile__("jmp *sys_glRects");
}
__attribute__((naked)) void wrap_glRectsv(void) {
    __asm__ __volatile__("jmp *sys_glRectsv");
}
__attribute__((naked)) void wrap_glRenderMode(void) {
    __asm__ __volatile__("jmp *sys_glRenderMode");
}
__attribute__((naked)) void wrap_glRotated(void) {
    __asm__ __volatile__("jmp *sys_glRotated");
}
__attribute__((naked)) void wrap_glRotatef(void) {
    __asm__ __volatile__("jmp *sys_glRotatef");
}
__attribute__((naked)) void wrap_glScaled(void) {
    __asm__ __volatile__("jmp *sys_glScaled");
}
__attribute__((naked)) void wrap_glScalef(void) {
    __asm__ __volatile__("jmp *sys_glScalef");
}
__attribute__((naked)) void wrap_glScissor(void) {
    __asm__ __volatile__("jmp *sys_glScissor");
}
__attribute__((naked)) void wrap_glSelectBuffer(void) {
    __asm__ __volatile__("jmp *sys_glSelectBuffer");
}
__attribute__((naked)) void wrap_glShadeModel(void) {
    __asm__ __volatile__("jmp *sys_glShadeModel");
}
__attribute__((naked)) void wrap_glStencilFunc(void) {
    __asm__ __volatile__("jmp *sys_glStencilFunc");
}
__attribute__((naked)) void wrap_glStencilMask(void) {
    __asm__ __volatile__("jmp *sys_glStencilMask");
}
__attribute__((naked)) void wrap_glStencilOp(void) {
    __asm__ __volatile__("jmp *sys_glStencilOp");
}
__attribute__((naked)) void wrap_glTexCoord1d(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord1d");
}
__attribute__((naked)) void wrap_glTexCoord1dv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord1dv");
}
__attribute__((naked)) void wrap_glTexCoord1f(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord1f");
}
__attribute__((naked)) void wrap_glTexCoord1fv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord1fv");
}
__attribute__((naked)) void wrap_glTexCoord1i(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord1i");
}
__attribute__((naked)) void wrap_glTexCoord1iv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord1iv");
}
__attribute__((naked)) void wrap_glTexCoord1s(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord1s");
}
__attribute__((naked)) void wrap_glTexCoord1sv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord1sv");
}
__attribute__((naked)) void wrap_glTexCoord2d(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord2d");
}
__attribute__((naked)) void wrap_glTexCoord2dv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord2dv");
}
__attribute__((naked)) void wrap_glTexCoord2f(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord2f");
}
__attribute__((naked)) void wrap_glTexCoord2fv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord2fv");
}
__attribute__((naked)) void wrap_glTexCoord2i(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord2i");
}
__attribute__((naked)) void wrap_glTexCoord2iv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord2iv");
}
__attribute__((naked)) void wrap_glTexCoord2s(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord2s");
}
__attribute__((naked)) void wrap_glTexCoord2sv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord2sv");
}
__attribute__((naked)) void wrap_glTexCoord3d(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord3d");
}
__attribute__((naked)) void wrap_glTexCoord3dv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord3dv");
}
__attribute__((naked)) void wrap_glTexCoord3f(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord3f");
}
__attribute__((naked)) void wrap_glTexCoord3fv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord3fv");
}
__attribute__((naked)) void wrap_glTexCoord3i(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord3i");
}
__attribute__((naked)) void wrap_glTexCoord3iv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord3iv");
}
__attribute__((naked)) void wrap_glTexCoord3s(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord3s");
}
__attribute__((naked)) void wrap_glTexCoord3sv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord3sv");
}
__attribute__((naked)) void wrap_glTexCoord4d(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord4d");
}
__attribute__((naked)) void wrap_glTexCoord4dv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord4dv");
}
__attribute__((naked)) void wrap_glTexCoord4f(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord4f");
}
__attribute__((naked)) void wrap_glTexCoord4fv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord4fv");
}
__attribute__((naked)) void wrap_glTexCoord4i(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord4i");
}
__attribute__((naked)) void wrap_glTexCoord4iv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord4iv");
}
__attribute__((naked)) void wrap_glTexCoord4s(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord4s");
}
__attribute__((naked)) void wrap_glTexCoord4sv(void) {
    __asm__ __volatile__("jmp *sys_glTexCoord4sv");
}
__attribute__((naked)) void wrap_glTexCoordPointer(void) {
    __asm__ __volatile__("jmp *sys_glTexCoordPointer");
}
__attribute__((naked)) void wrap_glTexEnvf(void) {
    __asm__ __volatile__("jmp *sys_glTexEnvf");
}
__attribute__((naked)) void wrap_glTexEnvfv(void) {
    __asm__ __volatile__("jmp *sys_glTexEnvfv");
}
__attribute__((naked)) void wrap_glTexEnvi(void) {
    __asm__ __volatile__("jmp *sys_glTexEnvi");
}
__attribute__((naked)) void wrap_glTexEnviv(void) {
    __asm__ __volatile__("jmp *sys_glTexEnviv");
}
__attribute__((naked)) void wrap_glTexGend(void) {
    __asm__ __volatile__("jmp *sys_glTexGend");
}
__attribute__((naked)) void wrap_glTexGendv(void) {
    __asm__ __volatile__("jmp *sys_glTexGendv");
}
__attribute__((naked)) void wrap_glTexGenf(void) {
    __asm__ __volatile__("jmp *sys_glTexGenf");
}
__attribute__((naked)) void wrap_glTexGenfv(void) {
    __asm__ __volatile__("jmp *sys_glTexGenfv");
}
__attribute__((naked)) void wrap_glTexGeni(void) {
    __asm__ __volatile__("jmp *sys_glTexGeni");
}
__attribute__((naked)) void wrap_glTexGeniv(void) {
    __asm__ __volatile__("jmp *sys_glTexGeniv");
}
__attribute__((naked)) void wrap_glTexImage1D(void) {
    __asm__ __volatile__("jmp *sys_glTexImage1D");
}
__attribute__((naked)) void wrap_glTexImage2D(void) {
    __asm__ __volatile__("jmp *sys_glTexImage2D");
}
__attribute__((naked)) void wrap_glTexParameterf(void) {
    __asm__ __volatile__("jmp *sys_glTexParameterf");
}
__attribute__((naked)) void wrap_glTexParameterfv(void) {
    __asm__ __volatile__("jmp *sys_glTexParameterfv");
}
__attribute__((naked)) void wrap_glTexParameteri(void) {
    __asm__ __volatile__("jmp *sys_glTexParameteri");
}
__attribute__((naked)) void wrap_glTexParameteriv(void) {
    __asm__ __volatile__("jmp *sys_glTexParameteriv");
}
__attribute__((naked)) void wrap_glTexSubImage1D(void) {
    __asm__ __volatile__("jmp *sys_glTexSubImage1D");
}
__attribute__((naked)) void wrap_glTexSubImage2D(void) {
    __asm__ __volatile__("jmp *sys_glTexSubImage2D");
}
__attribute__((naked)) void wrap_glTranslated(void) {
    __asm__ __volatile__("jmp *sys_glTranslated");
}
__attribute__((naked)) void wrap_glTranslatef(void) {
    __asm__ __volatile__("jmp *sys_glTranslatef");
}
__attribute__((naked)) void wrap_glVertex2d(void) {
    __asm__ __volatile__("jmp *sys_glVertex2d");
}
__attribute__((naked)) void wrap_glVertex2dv(void) {
    __asm__ __volatile__("jmp *sys_glVertex2dv");
}
__attribute__((naked)) void wrap_glVertex2f(void) {
    __asm__ __volatile__("jmp *sys_glVertex2f");
}
__attribute__((naked)) void wrap_glVertex2fv(void) {
    __asm__ __volatile__("jmp *sys_glVertex2fv");
}
__attribute__((naked)) void wrap_glVertex2i(void) {
    __asm__ __volatile__("jmp *sys_glVertex2i");
}
__attribute__((naked)) void wrap_glVertex2iv(void) {
    __asm__ __volatile__("jmp *sys_glVertex2iv");
}
__attribute__((naked)) void wrap_glVertex2s(void) {
    __asm__ __volatile__("jmp *sys_glVertex2s");
}
__attribute__((naked)) void wrap_glVertex2sv(void) {
    __asm__ __volatile__("jmp *sys_glVertex2sv");
}
__attribute__((naked)) void wrap_glVertex3d(void) {
    __asm__ __volatile__("jmp *sys_glVertex3d");
}
__attribute__((naked)) void wrap_glVertex3dv(void) {
    __asm__ __volatile__("jmp *sys_glVertex3dv");
}
__attribute__((naked)) void wrap_glVertex3f(void) {
    __asm__ __volatile__("jmp *sys_glVertex3f");
}
__attribute__((naked)) void wrap_glVertex3fv(void) {
    __asm__ __volatile__("jmp *sys_glVertex3fv");
}
__attribute__((naked)) void wrap_glVertex3i(void) {
    __asm__ __volatile__("jmp *sys_glVertex3i");
}
__attribute__((naked)) void wrap_glVertex3iv(void) {
    __asm__ __volatile__("jmp *sys_glVertex3iv");
}
__attribute__((naked)) void wrap_glVertex3s(void) {
    __asm__ __volatile__("jmp *sys_glVertex3s");
}
__attribute__((naked)) void wrap_glVertex3sv(void) {
    __asm__ __volatile__("jmp *sys_glVertex3sv");
}
__attribute__((naked)) void wrap_glVertex4d(void) {
    __asm__ __volatile__("jmp *sys_glVertex4d");
}
__attribute__((naked)) void wrap_glVertex4dv(void) {
    __asm__ __volatile__("jmp *sys_glVertex4dv");
}
__attribute__((naked)) void wrap_glVertex4f(void) {
    __asm__ __volatile__("jmp *sys_glVertex4f");
}
__attribute__((naked)) void wrap_glVertex4fv(void) {
    __asm__ __volatile__("jmp *sys_glVertex4fv");
}
__attribute__((naked)) void wrap_glVertex4i(void) {
    __asm__ __volatile__("jmp *sys_glVertex4i");
}
__attribute__((naked)) void wrap_glVertex4iv(void) {
    __asm__ __volatile__("jmp *sys_glVertex4iv");
}
__attribute__((naked)) void wrap_glVertex4s(void) {
    __asm__ __volatile__("jmp *sys_glVertex4s");
}
__attribute__((naked)) void wrap_glVertex4sv(void) {
    __asm__ __volatile__("jmp *sys_glVertex4sv");
}
__attribute__((naked)) void wrap_glVertexPointer(void) {
    __asm__ __volatile__("jmp *sys_glVertexPointer");
}
__attribute__((naked)) void wrap_glViewport(void) {
    __asm__ __volatile__("jmp *sys_glViewport");
}
__attribute__((naked)) void wrap_wglChoosePixelFormat(void) {
    __asm__ __volatile__("jmp *sys_wglChoosePixelFormat");
}
__attribute__((naked)) void wrap_wglCopyContext(void) {
    __asm__ __volatile__("jmp *sys_wglCopyContext");
}
__attribute__((naked)) void wrap_wglCreateLayerContext(void) {
    __asm__ __volatile__("jmp *sys_wglCreateLayerContext");
}
__attribute__((naked)) void wrap_wglDescribeLayerPlane(void) {
    __asm__ __volatile__("jmp *sys_wglDescribeLayerPlane");
}
__attribute__((naked)) void wrap_wglDescribePixelFormat(void) {
    __asm__ __volatile__("jmp *sys_wglDescribePixelFormat");
}
__attribute__((naked)) void wrap_wglGetCurrentContext(void) {
    __asm__ __volatile__("jmp *sys_wglGetCurrentContext");
}
__attribute__((naked)) void wrap_wglGetCurrentDC(void) {
    __asm__ __volatile__("jmp *sys_wglGetCurrentDC");
}
__attribute__((naked)) void wrap_wglGetDefaultProcAddress(void) {
    __asm__ __volatile__("jmp *sys_wglGetDefaultProcAddress");
}
__attribute__((naked)) void wrap_wglGetLayerPaletteEntries(void) {
    __asm__ __volatile__("jmp *sys_wglGetLayerPaletteEntries");
}
__attribute__((naked)) void wrap_wglGetPixelFormat(void) {
    __asm__ __volatile__("jmp *sys_wglGetPixelFormat");
}
__attribute__((naked)) void wrap_wglRealizeLayerPalette(void) {
    __asm__ __volatile__("jmp *sys_wglRealizeLayerPalette");
}
__attribute__((naked)) void wrap_wglSetLayerPaletteEntries(void) {
    __asm__ __volatile__("jmp *sys_wglSetLayerPaletteEntries");
}
__attribute__((naked)) void wrap_wglSetPixelFormat(void) {
    __asm__ __volatile__("jmp *sys_wglSetPixelFormat");
}
__attribute__((naked)) void wrap_wglShareLists(void) {
    __asm__ __volatile__("jmp *sys_wglShareLists");
}
__attribute__((naked)) void wrap_wglSwapLayerBuffers(void) {
    __asm__ __volatile__("jmp *sys_wglSwapLayerBuffers");
}
__attribute__((naked)) void wrap_wglSwapMultipleBuffers(void) {
    __asm__ __volatile__("jmp *sys_wglSwapMultipleBuffers");
}
__attribute__((naked)) void wrap_wglUseFontBitmapsA(void) {
    __asm__ __volatile__("jmp *sys_wglUseFontBitmapsA");
}
__attribute__((naked)) void wrap_wglUseFontBitmapsW(void) {
    __asm__ __volatile__("jmp *sys_wglUseFontBitmapsW");
}
__attribute__((naked)) void wrap_wglUseFontOutlinesA(void) {
    __asm__ __volatile__("jmp *sys_wglUseFontOutlinesA");
}
__attribute__((naked)) void wrap_wglUseFontOutlinesW(void) {
    __asm__ __volatile__("jmp *sys_wglUseFontOutlinesW");
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinstDLL);
        
        char sysPath[MAX_PATH];
        GetSystemDirectoryA(sysPath, MAX_PATH);
        strcat(sysPath, "\\opengl32.dll");
        
        hSysGL = LoadLibraryA(sysPath);
        if (!hSysGL) {
            return FALSE;
        }
        
        LogMsg("[INIT] System opengl32.dll loaded from %s (base %p)\n", sysPath, hSysGL);
        PadInstall();
        WobbleMenuInstall();
        ExeMenuPatchInstall();

        sys_GlmfBeginGlsBlock = (void*)GetProcAddress(hSysGL, "GlmfBeginGlsBlock");
        sys_GlmfCloseMetaFile = (void*)GetProcAddress(hSysGL, "GlmfCloseMetaFile");
        sys_GlmfEndGlsBlock = (void*)GetProcAddress(hSysGL, "GlmfEndGlsBlock");
        sys_GlmfEndPlayback = (void*)GetProcAddress(hSysGL, "GlmfEndPlayback");
        sys_GlmfInitPlayback = (void*)GetProcAddress(hSysGL, "GlmfInitPlayback");
        sys_GlmfPlayGlsRecord = (void*)GetProcAddress(hSysGL, "GlmfPlayGlsRecord");
        sys_glAccum = (void*)GetProcAddress(hSysGL, "glAccum");
        sys_glAlphaFunc = (void*)GetProcAddress(hSysGL, "glAlphaFunc");
        sys_glAreTexturesResident = (void*)GetProcAddress(hSysGL, "glAreTexturesResident");
        sys_glArrayElement = (void*)GetProcAddress(hSysGL, "glArrayElement");
        sys_glBegin = (void*)GetProcAddress(hSysGL, "glBegin");
        sys_glBindTexture = (void*)GetProcAddress(hSysGL, "glBindTexture");
        sys_glBitmap = (void*)GetProcAddress(hSysGL, "glBitmap");
        sys_glBlendFunc = (void*)GetProcAddress(hSysGL, "glBlendFunc");
        sys_glCallList = (void*)GetProcAddress(hSysGL, "glCallList");
        sys_glCallLists = (void*)GetProcAddress(hSysGL, "glCallLists");
        sys_glClear = (void*)GetProcAddress(hSysGL, "glClear");
        sys_glClearAccum = (void*)GetProcAddress(hSysGL, "glClearAccum");
        sys_glClearColor = (void*)GetProcAddress(hSysGL, "glClearColor");
        sys_glClearDepth = (void*)GetProcAddress(hSysGL, "glClearDepth");
        sys_glClearIndex = (void*)GetProcAddress(hSysGL, "glClearIndex");
        sys_glClearStencil = (void*)GetProcAddress(hSysGL, "glClearStencil");
        sys_glClipPlane = (void*)GetProcAddress(hSysGL, "glClipPlane");
        sys_glColor3b = (void*)GetProcAddress(hSysGL, "glColor3b");
        sys_glColor3bv = (void*)GetProcAddress(hSysGL, "glColor3bv");
        sys_glColor3d = (void*)GetProcAddress(hSysGL, "glColor3d");
        sys_glColor3dv = (void*)GetProcAddress(hSysGL, "glColor3dv");
        sys_glColor3f = (void*)GetProcAddress(hSysGL, "glColor3f");
        sys_glColor3fv = (void*)GetProcAddress(hSysGL, "glColor3fv");
        sys_glColor3i = (void*)GetProcAddress(hSysGL, "glColor3i");
        sys_glColor3iv = (void*)GetProcAddress(hSysGL, "glColor3iv");
        sys_glColor3s = (void*)GetProcAddress(hSysGL, "glColor3s");
        sys_glColor3sv = (void*)GetProcAddress(hSysGL, "glColor3sv");
        sys_glColor3ub = (void*)GetProcAddress(hSysGL, "glColor3ub");
        sys_glColor3ubv = (void*)GetProcAddress(hSysGL, "glColor3ubv");
        sys_glColor3ui = (void*)GetProcAddress(hSysGL, "glColor3ui");
        sys_glColor3uiv = (void*)GetProcAddress(hSysGL, "glColor3uiv");
        sys_glColor3us = (void*)GetProcAddress(hSysGL, "glColor3us");
        sys_glColor3usv = (void*)GetProcAddress(hSysGL, "glColor3usv");
        sys_glColor4b = (void*)GetProcAddress(hSysGL, "glColor4b");
        sys_glColor4bv = (void*)GetProcAddress(hSysGL, "glColor4bv");
        sys_glColor4d = (void*)GetProcAddress(hSysGL, "glColor4d");
        sys_glColor4dv = (void*)GetProcAddress(hSysGL, "glColor4dv");
        sys_glColor4f = (void*)GetProcAddress(hSysGL, "glColor4f");
        sys_glColor4fv = (void*)GetProcAddress(hSysGL, "glColor4fv");
        sys_glColor4i = (void*)GetProcAddress(hSysGL, "glColor4i");
        sys_glColor4iv = (void*)GetProcAddress(hSysGL, "glColor4iv");
        sys_glColor4s = (void*)GetProcAddress(hSysGL, "glColor4s");
        sys_glColor4sv = (void*)GetProcAddress(hSysGL, "glColor4sv");
        sys_glColor4ub = (void*)GetProcAddress(hSysGL, "glColor4ub");
        sys_glColor4ubv = (void*)GetProcAddress(hSysGL, "glColor4ubv");
        sys_glColor4ui = (void*)GetProcAddress(hSysGL, "glColor4ui");
        sys_glColor4uiv = (void*)GetProcAddress(hSysGL, "glColor4uiv");
        sys_glColor4us = (void*)GetProcAddress(hSysGL, "glColor4us");
        sys_glColor4usv = (void*)GetProcAddress(hSysGL, "glColor4usv");
        sys_glColorMask = (void*)GetProcAddress(hSysGL, "glColorMask");
        sys_glColorMaterial = (void*)GetProcAddress(hSysGL, "glColorMaterial");
        sys_glColorPointer = (void*)GetProcAddress(hSysGL, "glColorPointer");
        sys_glCopyPixels = (void*)GetProcAddress(hSysGL, "glCopyPixels");
        sys_glCopyTexImage1D = (void*)GetProcAddress(hSysGL, "glCopyTexImage1D");
        sys_glCopyTexImage2D = (void*)GetProcAddress(hSysGL, "glCopyTexImage2D");
        sys_glCopyTexSubImage1D = (void*)GetProcAddress(hSysGL, "glCopyTexSubImage1D");
        sys_glCopyTexSubImage2D = (void*)GetProcAddress(hSysGL, "glCopyTexSubImage2D");
        sys_glCullFace = (void*)GetProcAddress(hSysGL, "glCullFace");
        sys_glDebugEntry = (void*)GetProcAddress(hSysGL, "glDebugEntry");
        sys_glDeleteLists = (void*)GetProcAddress(hSysGL, "glDeleteLists");
        sys_glDeleteTextures = (void*)GetProcAddress(hSysGL, "glDeleteTextures");
        sys_glDepthFunc = (void*)GetProcAddress(hSysGL, "glDepthFunc");
        sys_glDepthMask = (void*)GetProcAddress(hSysGL, "glDepthMask");
        sys_glDepthRange = (void*)GetProcAddress(hSysGL, "glDepthRange");
        sys_glDisable = (void*)GetProcAddress(hSysGL, "glDisable");
        sys_glDisableClientState = (void*)GetProcAddress(hSysGL, "glDisableClientState");
        sys_glDrawArrays = (void*)GetProcAddress(hSysGL, "glDrawArrays");
        sys_glDrawBuffer = (void*)GetProcAddress(hSysGL, "glDrawBuffer");
        sys_glDrawElements = (void*)GetProcAddress(hSysGL, "glDrawElements");
        sys_glDrawPixels = (void*)GetProcAddress(hSysGL, "glDrawPixels");
        sys_glEdgeFlag = (void*)GetProcAddress(hSysGL, "glEdgeFlag");
        sys_glEdgeFlagPointer = (void*)GetProcAddress(hSysGL, "glEdgeFlagPointer");
        sys_glEdgeFlagv = (void*)GetProcAddress(hSysGL, "glEdgeFlagv");
        sys_glEnable = (void*)GetProcAddress(hSysGL, "glEnable");
        sys_glEnableClientState = (void*)GetProcAddress(hSysGL, "glEnableClientState");
        sys_glEnd = (void*)GetProcAddress(hSysGL, "glEnd");
        sys_glEndList = (void*)GetProcAddress(hSysGL, "glEndList");
        sys_glEvalCoord1d = (void*)GetProcAddress(hSysGL, "glEvalCoord1d");
        sys_glEvalCoord1dv = (void*)GetProcAddress(hSysGL, "glEvalCoord1dv");
        sys_glEvalCoord1f = (void*)GetProcAddress(hSysGL, "glEvalCoord1f");
        sys_glEvalCoord1fv = (void*)GetProcAddress(hSysGL, "glEvalCoord1fv");
        sys_glEvalCoord2d = (void*)GetProcAddress(hSysGL, "glEvalCoord2d");
        sys_glEvalCoord2dv = (void*)GetProcAddress(hSysGL, "glEvalCoord2dv");
        sys_glEvalCoord2f = (void*)GetProcAddress(hSysGL, "glEvalCoord2f");
        sys_glEvalCoord2fv = (void*)GetProcAddress(hSysGL, "glEvalCoord2fv");
        sys_glEvalMesh1 = (void*)GetProcAddress(hSysGL, "glEvalMesh1");
        sys_glEvalMesh2 = (void*)GetProcAddress(hSysGL, "glEvalMesh2");
        sys_glEvalPoint1 = (void*)GetProcAddress(hSysGL, "glEvalPoint1");
        sys_glEvalPoint2 = (void*)GetProcAddress(hSysGL, "glEvalPoint2");
        sys_glFeedbackBuffer = (void*)GetProcAddress(hSysGL, "glFeedbackBuffer");
        sys_glFinish = (void*)GetProcAddress(hSysGL, "glFinish");
        sys_glFlush = (void*)GetProcAddress(hSysGL, "glFlush");
        sys_glFogf = (void*)GetProcAddress(hSysGL, "glFogf");
        sys_glFogfv = (void*)GetProcAddress(hSysGL, "glFogfv");
        sys_glFogi = (void*)GetProcAddress(hSysGL, "glFogi");
        sys_glFogiv = (void*)GetProcAddress(hSysGL, "glFogiv");
        sys_glFrontFace = (void*)GetProcAddress(hSysGL, "glFrontFace");
        sys_glFrustum = (void*)GetProcAddress(hSysGL, "glFrustum");
        sys_glGenLists = (void*)GetProcAddress(hSysGL, "glGenLists");
        sys_glGenTextures = (void*)GetProcAddress(hSysGL, "glGenTextures");
        sys_glGetBooleanv = (void*)GetProcAddress(hSysGL, "glGetBooleanv");
        sys_glGetClipPlane = (void*)GetProcAddress(hSysGL, "glGetClipPlane");
        sys_glGetDoublev = (void*)GetProcAddress(hSysGL, "glGetDoublev");
        sys_glGetError = (void*)GetProcAddress(hSysGL, "glGetError");
        sys_glGetFloatv = (void*)GetProcAddress(hSysGL, "glGetFloatv");
        sys_glGetIntegerv = (void*)GetProcAddress(hSysGL, "glGetIntegerv");
        sys_glGetLightfv = (void*)GetProcAddress(hSysGL, "glGetLightfv");
        sys_glGetLightiv = (void*)GetProcAddress(hSysGL, "glGetLightiv");
        sys_glGetMapdv = (void*)GetProcAddress(hSysGL, "glGetMapdv");
        sys_glGetMapfv = (void*)GetProcAddress(hSysGL, "glGetMapfv");
        sys_glGetMapiv = (void*)GetProcAddress(hSysGL, "glGetMapiv");
        sys_glGetMaterialfv = (void*)GetProcAddress(hSysGL, "glGetMaterialfv");
        sys_glGetMaterialiv = (void*)GetProcAddress(hSysGL, "glGetMaterialiv");
        sys_glGetPixelMapfv = (void*)GetProcAddress(hSysGL, "glGetPixelMapfv");
        sys_glGetPixelMapuiv = (void*)GetProcAddress(hSysGL, "glGetPixelMapuiv");
        sys_glGetPixelMapusv = (void*)GetProcAddress(hSysGL, "glGetPixelMapusv");
        sys_glGetPointerv = (void*)GetProcAddress(hSysGL, "glGetPointerv");
        sys_glGetPolygonStipple = (void*)GetProcAddress(hSysGL, "glGetPolygonStipple");
        sys_glGetString = (void*)GetProcAddress(hSysGL, "glGetString");
        sys_glGetTexEnvfv = (void*)GetProcAddress(hSysGL, "glGetTexEnvfv");
        sys_glGetTexEnviv = (void*)GetProcAddress(hSysGL, "glGetTexEnviv");
        sys_glGetTexGendv = (void*)GetProcAddress(hSysGL, "glGetTexGendv");
        sys_glGetTexGenfv = (void*)GetProcAddress(hSysGL, "glGetTexGenfv");
        sys_glGetTexGeniv = (void*)GetProcAddress(hSysGL, "glGetTexGeniv");
        sys_glGetTexImage = (void*)GetProcAddress(hSysGL, "glGetTexImage");
        sys_glGetTexLevelParameterfv = (void*)GetProcAddress(hSysGL, "glGetTexLevelParameterfv");
        sys_glGetTexLevelParameteriv = (void*)GetProcAddress(hSysGL, "glGetTexLevelParameteriv");
        sys_glGetTexParameterfv = (void*)GetProcAddress(hSysGL, "glGetTexParameterfv");
        sys_glGetTexParameteriv = (void*)GetProcAddress(hSysGL, "glGetTexParameteriv");
        sys_glHint = (void*)GetProcAddress(hSysGL, "glHint");
        sys_glIndexMask = (void*)GetProcAddress(hSysGL, "glIndexMask");
        sys_glIndexPointer = (void*)GetProcAddress(hSysGL, "glIndexPointer");
        sys_glIndexd = (void*)GetProcAddress(hSysGL, "glIndexd");
        sys_glIndexdv = (void*)GetProcAddress(hSysGL, "glIndexdv");
        sys_glIndexf = (void*)GetProcAddress(hSysGL, "glIndexf");
        sys_glIndexfv = (void*)GetProcAddress(hSysGL, "glIndexfv");
        sys_glIndexi = (void*)GetProcAddress(hSysGL, "glIndexi");
        sys_glIndexiv = (void*)GetProcAddress(hSysGL, "glIndexiv");
        sys_glIndexs = (void*)GetProcAddress(hSysGL, "glIndexs");
        sys_glIndexsv = (void*)GetProcAddress(hSysGL, "glIndexsv");
        sys_glIndexub = (void*)GetProcAddress(hSysGL, "glIndexub");
        sys_glIndexubv = (void*)GetProcAddress(hSysGL, "glIndexubv");
        sys_glInitNames = (void*)GetProcAddress(hSysGL, "glInitNames");
        sys_glInterleavedArrays = (void*)GetProcAddress(hSysGL, "glInterleavedArrays");
        sys_glIsEnabled = (void*)GetProcAddress(hSysGL, "glIsEnabled");
        sys_glIsList = (void*)GetProcAddress(hSysGL, "glIsList");
        sys_glIsTexture = (void*)GetProcAddress(hSysGL, "glIsTexture");
        sys_glLightModelf = (void*)GetProcAddress(hSysGL, "glLightModelf");
        sys_glLightModelfv = (void*)GetProcAddress(hSysGL, "glLightModelfv");
        sys_glLightModeli = (void*)GetProcAddress(hSysGL, "glLightModeli");
        sys_glLightModeliv = (void*)GetProcAddress(hSysGL, "glLightModeliv");
        sys_glLightf = (void*)GetProcAddress(hSysGL, "glLightf");
        sys_glLightfv = (void*)GetProcAddress(hSysGL, "glLightfv");
        sys_glLighti = (void*)GetProcAddress(hSysGL, "glLighti");
        sys_glLightiv = (void*)GetProcAddress(hSysGL, "glLightiv");
        sys_glLineStipple = (void*)GetProcAddress(hSysGL, "glLineStipple");
        sys_glLineWidth = (void*)GetProcAddress(hSysGL, "glLineWidth");
        sys_glListBase = (void*)GetProcAddress(hSysGL, "glListBase");
        sys_glLoadIdentity = (void*)GetProcAddress(hSysGL, "glLoadIdentity");
        sys_glLoadMatrixd = (void*)GetProcAddress(hSysGL, "glLoadMatrixd");
        sys_glLoadMatrixf = (void*)GetProcAddress(hSysGL, "glLoadMatrixf");
        sys_glLoadName = (void*)GetProcAddress(hSysGL, "glLoadName");
        sys_glLogicOp = (void*)GetProcAddress(hSysGL, "glLogicOp");
        sys_glMap1d = (void*)GetProcAddress(hSysGL, "glMap1d");
        sys_glMap1f = (void*)GetProcAddress(hSysGL, "glMap1f");
        sys_glMap2d = (void*)GetProcAddress(hSysGL, "glMap2d");
        sys_glMap2f = (void*)GetProcAddress(hSysGL, "glMap2f");
        sys_glMapGrid1d = (void*)GetProcAddress(hSysGL, "glMapGrid1d");
        sys_glMapGrid1f = (void*)GetProcAddress(hSysGL, "glMapGrid1f");
        sys_glMapGrid2d = (void*)GetProcAddress(hSysGL, "glMapGrid2d");
        sys_glMapGrid2f = (void*)GetProcAddress(hSysGL, "glMapGrid2f");
        sys_glMaterialf = (void*)GetProcAddress(hSysGL, "glMaterialf");
        sys_glMaterialfv = (void*)GetProcAddress(hSysGL, "glMaterialfv");
        sys_glMateriali = (void*)GetProcAddress(hSysGL, "glMateriali");
        sys_glMaterialiv = (void*)GetProcAddress(hSysGL, "glMaterialiv");
        sys_glMatrixMode = (void*)GetProcAddress(hSysGL, "glMatrixMode");
        sys_glMultMatrixd = (void*)GetProcAddress(hSysGL, "glMultMatrixd");
        sys_glMultMatrixf = (void*)GetProcAddress(hSysGL, "glMultMatrixf");
        sys_glNewList = (void*)GetProcAddress(hSysGL, "glNewList");
        sys_glNormal3b = (void*)GetProcAddress(hSysGL, "glNormal3b");
        sys_glNormal3bv = (void*)GetProcAddress(hSysGL, "glNormal3bv");
        sys_glNormal3d = (void*)GetProcAddress(hSysGL, "glNormal3d");
        sys_glNormal3dv = (void*)GetProcAddress(hSysGL, "glNormal3dv");
        sys_glNormal3f = (void*)GetProcAddress(hSysGL, "glNormal3f");
        sys_glNormal3fv = (void*)GetProcAddress(hSysGL, "glNormal3fv");
        sys_glNormal3i = (void*)GetProcAddress(hSysGL, "glNormal3i");
        sys_glNormal3iv = (void*)GetProcAddress(hSysGL, "glNormal3iv");
        sys_glNormal3s = (void*)GetProcAddress(hSysGL, "glNormal3s");
        sys_glNormal3sv = (void*)GetProcAddress(hSysGL, "glNormal3sv");
        sys_glNormalPointer = (void*)GetProcAddress(hSysGL, "glNormalPointer");
        sys_glOrtho = (void*)GetProcAddress(hSysGL, "glOrtho");
        sys_glPassThrough = (void*)GetProcAddress(hSysGL, "glPassThrough");
        sys_glPixelMapfv = (void*)GetProcAddress(hSysGL, "glPixelMapfv");
        sys_glPixelMapuiv = (void*)GetProcAddress(hSysGL, "glPixelMapuiv");
        sys_glPixelMapusv = (void*)GetProcAddress(hSysGL, "glPixelMapusv");
        sys_glPixelStoref = (void*)GetProcAddress(hSysGL, "glPixelStoref");
        sys_glPixelStorei = (void*)GetProcAddress(hSysGL, "glPixelStorei");
        sys_glPixelTransferf = (void*)GetProcAddress(hSysGL, "glPixelTransferf");
        sys_glPixelTransferi = (void*)GetProcAddress(hSysGL, "glPixelTransferi");
        sys_glPixelZoom = (void*)GetProcAddress(hSysGL, "glPixelZoom");
        sys_glPointSize = (void*)GetProcAddress(hSysGL, "glPointSize");
        sys_glPolygonMode = (void*)GetProcAddress(hSysGL, "glPolygonMode");
        sys_glPolygonOffset = (void*)GetProcAddress(hSysGL, "glPolygonOffset");
        sys_glPolygonStipple = (void*)GetProcAddress(hSysGL, "glPolygonStipple");
        sys_glPopAttrib = (void*)GetProcAddress(hSysGL, "glPopAttrib");
        sys_glPopClientAttrib = (void*)GetProcAddress(hSysGL, "glPopClientAttrib");
        sys_glPopMatrix = (void*)GetProcAddress(hSysGL, "glPopMatrix");
        sys_glPopName = (void*)GetProcAddress(hSysGL, "glPopName");
        sys_glPrioritizeTextures = (void*)GetProcAddress(hSysGL, "glPrioritizeTextures");
        sys_glPushAttrib = (void*)GetProcAddress(hSysGL, "glPushAttrib");
        sys_glPushClientAttrib = (void*)GetProcAddress(hSysGL, "glPushClientAttrib");
        sys_glPushMatrix = (void*)GetProcAddress(hSysGL, "glPushMatrix");
        sys_glPushName = (void*)GetProcAddress(hSysGL, "glPushName");
        sys_glRasterPos2d = (void*)GetProcAddress(hSysGL, "glRasterPos2d");
        sys_glRasterPos2dv = (void*)GetProcAddress(hSysGL, "glRasterPos2dv");
        sys_glRasterPos2f = (void*)GetProcAddress(hSysGL, "glRasterPos2f");
        sys_glRasterPos2fv = (void*)GetProcAddress(hSysGL, "glRasterPos2fv");
        sys_glRasterPos2i = (void*)GetProcAddress(hSysGL, "glRasterPos2i");
        sys_glRasterPos2iv = (void*)GetProcAddress(hSysGL, "glRasterPos2iv");
        sys_glRasterPos2s = (void*)GetProcAddress(hSysGL, "glRasterPos2s");
        sys_glRasterPos2sv = (void*)GetProcAddress(hSysGL, "glRasterPos2sv");
        sys_glRasterPos3d = (void*)GetProcAddress(hSysGL, "glRasterPos3d");
        sys_glRasterPos3dv = (void*)GetProcAddress(hSysGL, "glRasterPos3dv");
        sys_glRasterPos3f = (void*)GetProcAddress(hSysGL, "glRasterPos3f");
        sys_glRasterPos3fv = (void*)GetProcAddress(hSysGL, "glRasterPos3fv");
        sys_glRasterPos3i = (void*)GetProcAddress(hSysGL, "glRasterPos3i");
        sys_glRasterPos3iv = (void*)GetProcAddress(hSysGL, "glRasterPos3iv");
        sys_glRasterPos3s = (void*)GetProcAddress(hSysGL, "glRasterPos3s");
        sys_glRasterPos3sv = (void*)GetProcAddress(hSysGL, "glRasterPos3sv");
        sys_glRasterPos4d = (void*)GetProcAddress(hSysGL, "glRasterPos4d");
        sys_glRasterPos4dv = (void*)GetProcAddress(hSysGL, "glRasterPos4dv");
        sys_glRasterPos4f = (void*)GetProcAddress(hSysGL, "glRasterPos4f");
        sys_glRasterPos4fv = (void*)GetProcAddress(hSysGL, "glRasterPos4fv");
        sys_glRasterPos4i = (void*)GetProcAddress(hSysGL, "glRasterPos4i");
        sys_glRasterPos4iv = (void*)GetProcAddress(hSysGL, "glRasterPos4iv");
        sys_glRasterPos4s = (void*)GetProcAddress(hSysGL, "glRasterPos4s");
        sys_glRasterPos4sv = (void*)GetProcAddress(hSysGL, "glRasterPos4sv");
        sys_glReadBuffer = (void*)GetProcAddress(hSysGL, "glReadBuffer");
        sys_glReadPixels = (void*)GetProcAddress(hSysGL, "glReadPixels");
        sys_glRectd = (void*)GetProcAddress(hSysGL, "glRectd");
        sys_glRectdv = (void*)GetProcAddress(hSysGL, "glRectdv");
        sys_glRectf = (void*)GetProcAddress(hSysGL, "glRectf");
        sys_glRectfv = (void*)GetProcAddress(hSysGL, "glRectfv");
        sys_glRecti = (void*)GetProcAddress(hSysGL, "glRecti");
        sys_glRectiv = (void*)GetProcAddress(hSysGL, "glRectiv");
        sys_glRects = (void*)GetProcAddress(hSysGL, "glRects");
        sys_glRectsv = (void*)GetProcAddress(hSysGL, "glRectsv");
        sys_glRenderMode = (void*)GetProcAddress(hSysGL, "glRenderMode");
        sys_glRotated = (void*)GetProcAddress(hSysGL, "glRotated");
        sys_glRotatef = (void*)GetProcAddress(hSysGL, "glRotatef");
        sys_glScaled = (void*)GetProcAddress(hSysGL, "glScaled");
        sys_glScalef = (void*)GetProcAddress(hSysGL, "glScalef");
        sys_glScissor = (void*)GetProcAddress(hSysGL, "glScissor");
        sys_glSelectBuffer = (void*)GetProcAddress(hSysGL, "glSelectBuffer");
        sys_glShadeModel = (void*)GetProcAddress(hSysGL, "glShadeModel");
        sys_glStencilFunc = (void*)GetProcAddress(hSysGL, "glStencilFunc");
        sys_glStencilMask = (void*)GetProcAddress(hSysGL, "glStencilMask");
        sys_glStencilOp = (void*)GetProcAddress(hSysGL, "glStencilOp");
        sys_glTexCoord1d = (void*)GetProcAddress(hSysGL, "glTexCoord1d");
        sys_glTexCoord1dv = (void*)GetProcAddress(hSysGL, "glTexCoord1dv");
        sys_glTexCoord1f = (void*)GetProcAddress(hSysGL, "glTexCoord1f");
        sys_glTexCoord1fv = (void*)GetProcAddress(hSysGL, "glTexCoord1fv");
        sys_glTexCoord1i = (void*)GetProcAddress(hSysGL, "glTexCoord1i");
        sys_glTexCoord1iv = (void*)GetProcAddress(hSysGL, "glTexCoord1iv");
        sys_glTexCoord1s = (void*)GetProcAddress(hSysGL, "glTexCoord1s");
        sys_glTexCoord1sv = (void*)GetProcAddress(hSysGL, "glTexCoord1sv");
        sys_glTexCoord2d = (void*)GetProcAddress(hSysGL, "glTexCoord2d");
        sys_glTexCoord2dv = (void*)GetProcAddress(hSysGL, "glTexCoord2dv");
        sys_glTexCoord2f = (void*)GetProcAddress(hSysGL, "glTexCoord2f");
        sys_glTexCoord2fv = (void*)GetProcAddress(hSysGL, "glTexCoord2fv");
        sys_glTexCoord2i = (void*)GetProcAddress(hSysGL, "glTexCoord2i");
        sys_glTexCoord2iv = (void*)GetProcAddress(hSysGL, "glTexCoord2iv");
        sys_glTexCoord2s = (void*)GetProcAddress(hSysGL, "glTexCoord2s");
        sys_glTexCoord2sv = (void*)GetProcAddress(hSysGL, "glTexCoord2sv");
        sys_glTexCoord3d = (void*)GetProcAddress(hSysGL, "glTexCoord3d");
        sys_glTexCoord3dv = (void*)GetProcAddress(hSysGL, "glTexCoord3dv");
        sys_glTexCoord3f = (void*)GetProcAddress(hSysGL, "glTexCoord3f");
        sys_glTexCoord3fv = (void*)GetProcAddress(hSysGL, "glTexCoord3fv");
        sys_glTexCoord3i = (void*)GetProcAddress(hSysGL, "glTexCoord3i");
        sys_glTexCoord3iv = (void*)GetProcAddress(hSysGL, "glTexCoord3iv");
        sys_glTexCoord3s = (void*)GetProcAddress(hSysGL, "glTexCoord3s");
        sys_glTexCoord3sv = (void*)GetProcAddress(hSysGL, "glTexCoord3sv");
        sys_glTexCoord4d = (void*)GetProcAddress(hSysGL, "glTexCoord4d");
        sys_glTexCoord4dv = (void*)GetProcAddress(hSysGL, "glTexCoord4dv");
        sys_glTexCoord4f = (void*)GetProcAddress(hSysGL, "glTexCoord4f");
        sys_glTexCoord4fv = (void*)GetProcAddress(hSysGL, "glTexCoord4fv");
        sys_glTexCoord4i = (void*)GetProcAddress(hSysGL, "glTexCoord4i");
        sys_glTexCoord4iv = (void*)GetProcAddress(hSysGL, "glTexCoord4iv");
        sys_glTexCoord4s = (void*)GetProcAddress(hSysGL, "glTexCoord4s");
        sys_glTexCoord4sv = (void*)GetProcAddress(hSysGL, "glTexCoord4sv");
        sys_glTexCoordPointer = (void*)GetProcAddress(hSysGL, "glTexCoordPointer");
        sys_glTexEnvf = (void*)GetProcAddress(hSysGL, "glTexEnvf");
        sys_glTexEnvfv = (void*)GetProcAddress(hSysGL, "glTexEnvfv");
        sys_glTexEnvi = (void*)GetProcAddress(hSysGL, "glTexEnvi");
        sys_glTexEnviv = (void*)GetProcAddress(hSysGL, "glTexEnviv");
        sys_glTexGend = (void*)GetProcAddress(hSysGL, "glTexGend");
        sys_glTexGendv = (void*)GetProcAddress(hSysGL, "glTexGendv");
        sys_glTexGenf = (void*)GetProcAddress(hSysGL, "glTexGenf");
        sys_glTexGenfv = (void*)GetProcAddress(hSysGL, "glTexGenfv");
        sys_glTexGeni = (void*)GetProcAddress(hSysGL, "glTexGeni");
        sys_glTexGeniv = (void*)GetProcAddress(hSysGL, "glTexGeniv");
        sys_glTexImage1D = (void*)GetProcAddress(hSysGL, "glTexImage1D");
        sys_glTexImage2D = (void*)GetProcAddress(hSysGL, "glTexImage2D");
        sys_glTexParameterf = (void*)GetProcAddress(hSysGL, "glTexParameterf");
        sys_glTexParameterfv = (void*)GetProcAddress(hSysGL, "glTexParameterfv");
        sys_glTexParameteri = (void*)GetProcAddress(hSysGL, "glTexParameteri");
        sys_glTexParameteriv = (void*)GetProcAddress(hSysGL, "glTexParameteriv");
        sys_glTexSubImage1D = (void*)GetProcAddress(hSysGL, "glTexSubImage1D");
        sys_glTexSubImage2D = (void*)GetProcAddress(hSysGL, "glTexSubImage2D");
        sys_glTranslated = (void*)GetProcAddress(hSysGL, "glTranslated");
        sys_glTranslatef = (void*)GetProcAddress(hSysGL, "glTranslatef");
        sys_glVertex2d = (void*)GetProcAddress(hSysGL, "glVertex2d");
        sys_glVertex2dv = (void*)GetProcAddress(hSysGL, "glVertex2dv");
        sys_glVertex2f = (void*)GetProcAddress(hSysGL, "glVertex2f");
        sys_glVertex2fv = (void*)GetProcAddress(hSysGL, "glVertex2fv");
        sys_glVertex2i = (void*)GetProcAddress(hSysGL, "glVertex2i");
        sys_glVertex2iv = (void*)GetProcAddress(hSysGL, "glVertex2iv");
        sys_glVertex2s = (void*)GetProcAddress(hSysGL, "glVertex2s");
        sys_glVertex2sv = (void*)GetProcAddress(hSysGL, "glVertex2sv");
        sys_glVertex3d = (void*)GetProcAddress(hSysGL, "glVertex3d");
        sys_glVertex3dv = (void*)GetProcAddress(hSysGL, "glVertex3dv");
        sys_glVertex3f = (void*)GetProcAddress(hSysGL, "glVertex3f");
        sys_glVertex3fv = (void*)GetProcAddress(hSysGL, "glVertex3fv");
        sys_glVertex3i = (void*)GetProcAddress(hSysGL, "glVertex3i");
        sys_glVertex3iv = (void*)GetProcAddress(hSysGL, "glVertex3iv");
        sys_glVertex3s = (void*)GetProcAddress(hSysGL, "glVertex3s");
        sys_glVertex3sv = (void*)GetProcAddress(hSysGL, "glVertex3sv");
        sys_glVertex4d = (void*)GetProcAddress(hSysGL, "glVertex4d");
        sys_glVertex4dv = (void*)GetProcAddress(hSysGL, "glVertex4dv");
        sys_glVertex4f = (void*)GetProcAddress(hSysGL, "glVertex4f");
        sys_glVertex4fv = (void*)GetProcAddress(hSysGL, "glVertex4fv");
        sys_glVertex4i = (void*)GetProcAddress(hSysGL, "glVertex4i");
        sys_glVertex4iv = (void*)GetProcAddress(hSysGL, "glVertex4iv");
        sys_glVertex4s = (void*)GetProcAddress(hSysGL, "glVertex4s");
        sys_glVertex4sv = (void*)GetProcAddress(hSysGL, "glVertex4sv");
        sys_glVertexPointer = (void*)GetProcAddress(hSysGL, "glVertexPointer");
        sys_glViewport = (void*)GetProcAddress(hSysGL, "glViewport");
        sys_wglChoosePixelFormat = (void*)GetProcAddress(hSysGL, "wglChoosePixelFormat");
        sys_wglCopyContext = (void*)GetProcAddress(hSysGL, "wglCopyContext");
        sys_wglCreateContext = (void*)GetProcAddress(hSysGL, "wglCreateContext");
        sys_wglCreateLayerContext = (void*)GetProcAddress(hSysGL, "wglCreateLayerContext");
        sys_wglDeleteContext = (void*)GetProcAddress(hSysGL, "wglDeleteContext");
        sys_wglDescribeLayerPlane = (void*)GetProcAddress(hSysGL, "wglDescribeLayerPlane");
        sys_wglDescribePixelFormat = (void*)GetProcAddress(hSysGL, "wglDescribePixelFormat");
        sys_wglGetCurrentContext = (void*)GetProcAddress(hSysGL, "wglGetCurrentContext");
        sys_wglGetCurrentDC = (void*)GetProcAddress(hSysGL, "wglGetCurrentDC");
        sys_wglGetDefaultProcAddress = (void*)GetProcAddress(hSysGL, "wglGetDefaultProcAddress");
        sys_wglGetLayerPaletteEntries = (void*)GetProcAddress(hSysGL, "wglGetLayerPaletteEntries");
        sys_wglGetPixelFormat = (void*)GetProcAddress(hSysGL, "wglGetPixelFormat");
        sys_wglGetProcAddress = (void*)GetProcAddress(hSysGL, "wglGetProcAddress");
        sys_wglMakeCurrent = (void*)GetProcAddress(hSysGL, "wglMakeCurrent");
        sys_wglRealizeLayerPalette = (void*)GetProcAddress(hSysGL, "wglRealizeLayerPalette");
        sys_wglSetLayerPaletteEntries = (void*)GetProcAddress(hSysGL, "wglSetLayerPaletteEntries");
        sys_wglSetPixelFormat = (void*)GetProcAddress(hSysGL, "wglSetPixelFormat");
        sys_wglShareLists = (void*)GetProcAddress(hSysGL, "wglShareLists");
        sys_wglSwapBuffers = (void*)GetProcAddress(hSysGL, "wglSwapBuffers");
        sys_wglSwapLayerBuffers = (void*)GetProcAddress(hSysGL, "wglSwapLayerBuffers");
        sys_wglSwapMultipleBuffers = (void*)GetProcAddress(hSysGL, "wglSwapMultipleBuffers");
        sys_wglUseFontBitmapsA = (void*)GetProcAddress(hSysGL, "wglUseFontBitmapsA");
        sys_wglUseFontBitmapsW = (void*)GetProcAddress(hSysGL, "wglUseFontBitmapsW");
        sys_wglUseFontOutlinesA = (void*)GetProcAddress(hSysGL, "wglUseFontOutlinesA");
        sys_wglUseFontOutlinesW = (void*)GetProcAddress(hSysGL, "wglUseFontOutlinesW");

        HMODULE hGdiplus = LoadLibraryA("gdiplus.dll");
        if (hGdiplus) {
            fn_GdiplusStartup = (GdiplusStartup_t)GetProcAddress(hGdiplus, "GdiplusStartup");
            fn_GdipLoadImageFromFile = (GdipLoadImageFromFile_t)GetProcAddress(hGdiplus, "GdipLoadImageFromFile");
            fn_GdipLoadImageFromStream = (GdipLoadImageFromStream_t)GetProcAddress(hGdiplus, "GdipLoadImageFromStream");
            { HMODULE hOle = LoadLibraryA("ole32.dll"); if (hOle) fn_CreateStreamOnHGlobal = (CreateStreamOnHGlobal_t)GetProcAddress(hOle, "CreateStreamOnHGlobal"); }
            fn_GdipGetImageWidth = (GdipGetImageWidth_t)GetProcAddress(hGdiplus, "GdipGetImageWidth");
            fn_GdipGetImageHeight = (GdipGetImageHeight_t)GetProcAddress(hGdiplus, "GdipGetImageHeight");
            fn_GdipBitmapLockBits = (GdipBitmapLockBits_t)GetProcAddress(hGdiplus, "GdipBitmapLockBits");
            fn_GdipBitmapUnlockBits = (GdipBitmapUnlockBits_t)GetProcAddress(hGdiplus, "GdipBitmapUnlockBits");
            fn_GdipDisposeImage = (GdipDisposeImage_t)GetProcAddress(hGdiplus, "GdipDisposeImage");
            
            if (fn_GdiplusStartup) {
                GdiplusStartupInput gdiInput = {1, NULL, FALSE, FALSE};
                fn_GdiplusStartup(&gdiplusToken, &gdiInput, NULL);
                LogMsg("[INIT] GDI+ Initialized for PNG normal maps\n");
            }
        }
    } else if (fdwReason == DLL_PROCESS_DETACH) {
        PadUninstall();
        if (g_log) {
            fclose(g_log);
            g_log = NULL;
        }
        if (hSysGL) {
            FreeLibrary(hSysGL);
            hSysGL = NULL;
        }
    }
    return TRUE;
}
