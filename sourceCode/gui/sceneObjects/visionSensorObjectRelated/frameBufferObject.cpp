#include <app.h>
#include <frameBufferObject.h>
#include <oglExt.h>
#include <QOpenGLContext>
#ifdef NEW_OPENGL
#include <modernGL/mglCompat.h>
#endif

CFrameBufferObject::CFrameBufferObject(bool native, int resX, int resY, bool useStencilBuffer)
    : QObject()
{
    TRACE_INTERNAL;

#ifdef USES_QGLWIDGET
    if (!oglExt::isFboAvailable())
        native = false;
#endif

    _native = native;
    _usingStencilBuffer = useStencilBuffer;

    _initialThread = QThread::currentThread();

#ifdef USES_QGLWIDGET
    if (_native)
    {
        unsigned int theMode = GL_DEPTH_COMPONENT;
        unsigned int attachment = oglExt::DEPTH_ATTACHMENT;
        if (_usingStencilBuffer)
        {
            theMode = oglExt::DEPTH24_STENCIL8;
            attachment = oglExt::DEPTH_STENCIL_ATTACHMENT;
        }

        oglExt::GenFramebuffers(1, &_fbo);
        oglExt::BindFramebuffer(oglExt::FRAMEBUFFER, _fbo);

        oglExt::GenRenderbuffers(1, &_fboDepthBuffer);
        oglExt::BindRenderbuffer(oglExt::RENDERBUFFER, _fboDepthBuffer);

        oglExt::RenderbufferStorage(oglExt::RENDERBUFFER, theMode, resX, resY);
        oglExt::FramebufferRenderbuffer(oglExt::FRAMEBUFFER, attachment, oglExt::RENDERBUFFER, _fboDepthBuffer);

        oglExt::GenRenderbuffers(1, &_fboPictureBuffer);
        oglExt::BindRenderbuffer(oglExt::RENDERBUFFER, _fboPictureBuffer);

        oglExt::RenderbufferStorage(oglExt::RENDERBUFFER, GL_RGB, resX, resY);
        oglExt::FramebufferRenderbuffer(oglExt::FRAMEBUFFER, oglExt::COLOR_ATTACHMENT0, oglExt::RENDERBUFFER,
                                        _fboPictureBuffer);
    }
    else
#endif
    {
        QOpenGLFramebufferObject::Attachment attachment = QOpenGLFramebufferObject::Depth;
        if (_usingStencilBuffer)
            attachment = QOpenGLFramebufferObject::CombinedDepthStencil;
        _frameBufferObject = new QOpenGLFramebufferObject(resX, resY, attachment, GL_TEXTURE_2D, GL_RGBA8); // GL_RGB);
    }
}

CFrameBufferObject::~CFrameBufferObject()
{
    TRACE_INTERNAL;
    // Releasing the frame buffer object requires a current context. The scene (and
    // with it its vision sensors) can be deleted after the GUI has already
    // destroyed the GL context, and calling into that context corrupts memory and
    // makes the application crash at exit.
    if (QOpenGLContext::currentContext() == nullptr)
    {
        _frameBufferObject = nullptr;
        return;
    }
    switchToNonFbo();
#ifdef USES_QGLWIDGET
    if (_native)
    {
        oglExt::DeleteRenderbuffers(1, &_fboPictureBuffer);
        oglExt::DeleteRenderbuffers(1, &_fboDepthBuffer);
        oglExt::DeleteFramebuffers(1, &_fbo);
    }
    else
#endif
        delete _frameBufferObject;
}

bool CFrameBufferObject::canBeDeleted()
{
    return (_initialThread == QThread::currentThread());
}

void CFrameBufferObject::switchToFbo()
{
    TRACE_INTERNAL;
#ifdef NEW_OPENGL
    // The modern renderer batches geometry and draws it lazily: everything that
    // was queued for the previous target has to be drawn before switching.
    mgl::flush();
#endif
#ifdef USES_QGLWIDGET
    if (_native)
        oglExt::BindFramebuffer(oglExt::FRAMEBUFFER, _fbo);
    else
#endif
        _frameBufferObject->bind();
}

void CFrameBufferObject::switchToNonFbo()
{
    TRACE_INTERNAL;
#ifdef NEW_OPENGL
    mgl::flush();
#endif
#ifdef USES_QGLWIDGET
    if (_native)
        oglExt::BindFramebuffer(oglExt::FRAMEBUFFER, 0);
    else
#endif
        _frameBufferObject->release();
}

bool CFrameBufferObject::getUsingStencilBuffer()
{
    return (_usingStencilBuffer);
}
