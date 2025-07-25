
#include <stdio.h>
#include <string.h>

#include "hzml.h"
#include "variables.h"

#define XP_UNIX
#include <smjs/jsapi.h>

JSContext *Hazel_smjs__context_fetch(void);
void       Hazel_smjs__context_toss(JSContext *cx);
char      *Hazel_smjs__do_HZML_Script(TagDef *tag);

#define HAZEL_SMJS__CXPOOL_DEPTH  10
#define HAZEL_SMJS__CX_SIZE       65536
#define HAZEL_SMJS__RT_SIZE (HAZEL_SMJS__CXPOOL_DEPTH * HAZEL_SMJS__CX_SIZE)

#define CXINUSE  1
#define CXFREE   0

JSRuntime *Hazel_smjs__rt = NULL;
JSContext *Hazel_smjs__cxpool[HAZEL_SMJS__CXPOOL_DEPTH];
int        Hazel_smjs__cxstat[HAZEL_SMJS__CXPOOL_DEPTH];


const char *plugin_version(void) { return "0.001"
	  " " __DATE__ " " __TIME__ " " __FILE__; }

const char *plugin_token(void) { return "smjs"; }


static JSBool Hazel_smjs__func_HZML(JSContext *cx, JSObject *obj,
			     uintN argc, jsval *argv, jsval *rval)
{
     JSString   *str;
     char  *renderedstring;

     str = JS_ValueToString(cx, argv[0]);
     if (!str)
	  renderedstring = my_strdup("");
     else {
	  char  *hzmlstring;

	  hzmlstring = JS_GetStringBytes(str);
	  renderedstring = hzmlsub(hzmlstring);
     }

     *rval = STRING_TO_JSVAL(
	  JS_NewStringCopyN(cx,renderedstring,strlen(renderedstring)));
     my_free(renderedstring);

     return JS_TRUE;
}

int plugin_init(void)
{

     Hazel_smjs__rt = JS_NewRuntime(HAZEL_SMJS__RT_SIZE);
     if (!Hazel_smjs__rt) {
	  hzerror("failed to load javascript runtime environment");
	  return PLUGIN_FAILED;
     }

     register_HZML_function("/HAZEL_SCRIPT", Hazel_smjs__do_HZML_Script);
     return PLUGIN_PASS;
}

JSContext *Hazel_smjs__context_fetch(void)
{
     int         i;
     JSContext  *cx = NULL;

     if (!Hazel_smjs__rt)
	  return cx;

     for (i = 0; i < HAZEL_SMJS__CXPOOL_DEPTH; i++) {
	  cx = Hazel_smjs__cxpool[i];

	  if (!cx) {
	       cx = JS_NewContext(Hazel_smjs__rt, HAZEL_SMJS__CX_SIZE);
	       if (!cx)
		    hzerror("failed to create javascript context");

	       Hazel_smjs__cxpool[i] = cx;
	       Hazel_smjs__cxstat[i] = CXINUSE;

	       break;
	  }
	  else if (!Hazel_smjs__cxstat[i]) {
	       Hazel_smjs__cxstat[i] = CXINUSE;

	       break;
	  }
	  else {
	       cx = NULL;
	  }
     }

     return cx;
}

void Hazel_smjs__context_toss(JSContext *cx)
{
     int         i;

     for (i = 0; i < HAZEL_SMJS__CXPOOL_DEPTH; i++) {
	  if (cx != Hazel_smjs__cxpool[i])
	       continue;

	  Hazel_smjs__cxstat[i] = CXFREE;
	  break;
     }

     return;
}



char *Hazel_smjs__do_HZML_Script(TagDef *tag)
{
     JSContext  *cx = NULL;
     JSObject   *glob;
     JSBool      ok;
     char       *script = NULL, *val;
     jsval       rval;
     JSString   *str;
     JSFunction *fun;

     /** Hazel-Script
	 Javascript in the body should return string to take its place.
     */

     if (!tag->body)
	  return my_strdup("");

     cx = Hazel_smjs__context_fetch();
     if (!cx)
	  return Hazel_HZML_output_error("failed to fetch javascript context");

     glob = JS_NewObject(cx, NULL, NULL, NULL);
     if (!glob) {
	  Hazel_smjs__context_toss(cx);  
	  return Hazel_HZML_output_error("failed to create javascript glob");
     }

     if (!JS_InitStandardClasses(cx, glob)) {
	  Hazel_smjs__context_toss(cx);
	  return Hazel_HZML_output_error("failed to init javascript classes");
     }

     /** Should use JS_DefineFunctions here instead, for mult. funcs **/
     fun = JS_DefineFunction(cx, glob, "HZML", Hazel_smjs__func_HZML, 1, 0);
     if (!fun)
	  hzdebug("failed to define javascript function HZML()");

     script = text_tostring(tag->body);
     ok = JS_EvaluateScript(cx, glob, script, strlen(script),
			    __FILE__, __LINE__, &rval);
     if (ok) {
	  str = JS_ValueToString(cx, rval);
	  val = str ? my_strdup(JS_GetStringBytes(str)) : my_strdup("");
     }
     else
	  val = Hazel_HZML_output_error("failed to evaluate javascript: %s",
	       script);

     my_free(script);
     Hazel_smjs__context_toss(cx);

     return val;
}

