#pragma once
#include <SDL3/SDL.h>
#ifdef PINKIE_OPENGL
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_opengl_glext.h>
#include <cstring>
#endif
namespace pinkie {
class GLEffect {
public:
    ~GLEffect(){reset();}
    bool ready()const{return ready_;}
    void reset(){
#ifdef PINKIE_OPENGL
        if(program_ && SDL_GL_GetCurrentContext()){delete_program_(program_);delete_arrays_(1,&vao_);}
        program_=vao_=0;
#endif
        ready_=false;attempted_=false;
    }
    bool draw(SDL_Renderer* renderer,const SDL_FRect& rect,int mode,int strength){
#ifdef PINKIE_OPENGL
        const char* driver=SDL_GetRendererName(renderer);
        if(!driver || std::strcmp(driver,"opengl"))return false;
        if(!SDL_FlushRenderer(renderer) || !SDL_GL_GetCurrentContext())return false;
        if(!attempted_){attempted_=true;ready_=initialize();}
        if(!ready_)return false;
        GLint program,vao,viewport[4],src_rgb,dst_rgb,src_alpha,dst_alpha,eq_rgb,eq_alpha;
        glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_VIEWPORT,viewport);
        glGetIntegerv(GL_BLEND_SRC_RGB,&src_rgb);glGetIntegerv(GL_BLEND_DST_RGB,&dst_rgb);glGetIntegerv(GL_BLEND_SRC_ALPHA,&src_alpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&dst_alpha);
        glGetIntegerv(GL_BLEND_EQUATION_RGB,&eq_rgb);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eq_alpha);
        const bool blend=glIsEnabled(GL_BLEND),scissor=glIsEnabled(GL_SCISSOR_TEST);
        int w=0,h=0;SDL_GetRenderOutputSize(renderer,&w,&h);
        glViewport(int(rect.x),h-int(rect.y+rect.h),int(rect.w),int(rect.h));
        glDisable(GL_SCISSOR_TEST);glEnable(GL_BLEND);blend_equation_(GL_FUNC_ADD,GL_FUNC_ADD);blend_func_(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        use_program_(program_);bind_arrays_(vao_);uniform_float_(strength_location_,strength/100.0f);uniform_int_(mode_location_,mode);
        glDrawArrays(GL_TRIANGLE_STRIP,0,4);
        bind_arrays_(GLuint(vao));use_program_(GLuint(program));glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
        blend_func_(src_rgb,dst_rgb,src_alpha,dst_alpha);blend_equation_(eq_rgb,eq_alpha);
        if(!blend){glDisable(GL_BLEND);}
        if(scissor)glEnable(GL_SCISSOR_TEST);
        return true;
#else
        (void)renderer;(void)rect;(void)mode;(void)strength;return false;
#endif
    }
private:
    bool attempted_=false,ready_=false;
#ifdef PINKIE_OPENGL
    GLuint program_=0,vao_=0;GLint strength_location_=-1,mode_location_=-1;
#define GL_FUNCTION(type,name) type name##_ = nullptr
    GL_FUNCTION(PFNGLCREATESHADERPROC,create_shader);GL_FUNCTION(PFNGLSHADERSOURCEPROC,shader_source);GL_FUNCTION(PFNGLCOMPILESHADERPROC,compile_shader);GL_FUNCTION(PFNGLGETSHADERIVPROC,get_shader);
    GL_FUNCTION(PFNGLDELETESHADERPROC,delete_shader);GL_FUNCTION(PFNGLCREATEPROGRAMPROC,create_program);GL_FUNCTION(PFNGLATTACHSHADERPROC,attach_shader);GL_FUNCTION(PFNGLLINKPROGRAMPROC,link_program);GL_FUNCTION(PFNGLGETPROGRAMIVPROC,get_program);
    GL_FUNCTION(PFNGLDELETEPROGRAMPROC,delete_program);GL_FUNCTION(PFNGLUSEPROGRAMPROC,use_program);GL_FUNCTION(PFNGLGENVERTEXARRAYSPROC,gen_arrays);GL_FUNCTION(PFNGLBINDVERTEXARRAYPROC,bind_arrays);GL_FUNCTION(PFNGLDELETEVERTEXARRAYSPROC,delete_arrays);
    GL_FUNCTION(PFNGLGETUNIFORMLOCATIONPROC,uniform_location);GL_FUNCTION(PFNGLUNIFORM1FPROC,uniform_float);GL_FUNCTION(PFNGLUNIFORM1IPROC,uniform_int);GL_FUNCTION(PFNGLBLENDFUNCSEPARATEPROC,blend_func);GL_FUNCTION(PFNGLBLENDEQUATIONSEPARATEPROC,blend_equation);
#undef GL_FUNCTION
    bool initialize(){
        int major=0,minor=0;const auto* version=glGetString(GL_VERSION);
        if(!version || SDL_sscanf(reinterpret_cast<const char*>(version),"%d.%d",&major,&minor)!=2 || major<3 || (major==3 && minor<3))return false;
#define LOAD(name,symbol) name##_ = reinterpret_cast<decltype(name##_)>(SDL_GL_GetProcAddress(symbol));if(!name##_)return false
        LOAD(create_shader,"glCreateShader");LOAD(shader_source,"glShaderSource");LOAD(compile_shader,"glCompileShader");LOAD(get_shader,"glGetShaderiv");LOAD(delete_shader,"glDeleteShader");
        LOAD(create_program,"glCreateProgram");LOAD(attach_shader,"glAttachShader");LOAD(link_program,"glLinkProgram");LOAD(get_program,"glGetProgramiv");LOAD(delete_program,"glDeleteProgram");LOAD(use_program,"glUseProgram");
        LOAD(gen_arrays,"glGenVertexArrays");LOAD(bind_arrays,"glBindVertexArray");LOAD(delete_arrays,"glDeleteVertexArrays");LOAD(uniform_location,"glGetUniformLocation");LOAD(uniform_float,"glUniform1f");LOAD(uniform_int,"glUniform1i");LOAD(blend_func,"glBlendFuncSeparate");LOAD(blend_equation,"glBlendEquationSeparate");
#undef LOAD
#ifdef PINKIE_TEST_BAD_SHADER
        const char* vertex="#version 330 core\nintentionally_invalid_shader";
#else
        const char* vertex="#version 330 core\nout vec2 uv;void main(){vec2 p=vec2((gl_VertexID&1)*2-1,(gl_VertexID>>1)*2-1);uv=p*.5+.5;gl_Position=vec4(p,0,1);}";
#endif
        const char* fragment="#version 330 core\nin vec2 uv;out vec4 color;uniform float strength;uniform int mode;void main(){float line=step(.5,fract((1.-uv.y)*256.));float alpha=line*.353;vec2 p=uv*2.-1.;if(mode==2)alpha+=min(1.,dot(p,p)*.5)*.216;color=vec4(0,0,0,min(.745,alpha*strength));}";
        auto compile=[&](GLenum kind,const char* source){GLuint shader=create_shader_(kind);shader_source_(shader,1,&source,nullptr);compile_shader_(shader);GLint ok=0;get_shader_(shader,GL_COMPILE_STATUS,&ok);if(!ok){delete_shader_(shader);return GLuint(0);}return shader;};
        GLuint vs=compile(GL_VERTEX_SHADER,vertex),fs=compile(GL_FRAGMENT_SHADER,fragment);
        if(!vs || !fs){if(vs)delete_shader_(vs);if(fs)delete_shader_(fs);return false;}
        program_=create_program_();attach_shader_(program_,vs);attach_shader_(program_,fs);link_program_(program_);delete_shader_(vs);delete_shader_(fs);
        GLint ok=0;get_program_(program_,GL_LINK_STATUS,&ok);if(!ok){delete_program_(program_);program_=0;return false;}
        gen_arrays_(1,&vao_);strength_location_=uniform_location_(program_,"strength");mode_location_=uniform_location_(program_,"mode");return vao_!=0;
    }
#endif
};
}
