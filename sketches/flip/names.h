/* SPDX-License-Identifier: MPL-2.0 */
/* Three sketches in one program: each keeps its files as they are, and its public names get the scene's in front. SCENE is defined
 * by the unit that includes this (scene_NAME_core.c, scene_NAME_app.c), before the sketch's own headers. */
#define FL_JOIN2(a, b) a##_##b
#define FL_JOIN(a, b) FL_JOIN2(a, b)
#define sk_init FL_JOIN(SCENE, sk_init)
#define sk_set FL_JOIN(SCENE, sk_set)
#define sk_render FL_JOIN(SCENE, sk_render)
#define sk_step FL_JOIN(SCENE, sk_step)
#define sk_deep FL_JOIN(SCENE, sk_deep)
#define SK_KNOB FL_JOIN(SCENE, SK_KNOB)
#define SK_DEF FL_JOIN(SCENE, SK_DEF)
#define SK_PAR FL_JOIN(SCENE, SK_PAR)
#define app_init FL_JOIN(SCENE, app_init)
#define app_render FL_JOIN(SCENE, app_render)
#define app_panic FL_JOIN(SCENE, app_panic)
#define app_ui_init FL_JOIN(SCENE, app_ui_init)
#define app_frame FL_JOIN(SCENE, app_frame)
#define app_input_only FL_JOIN(SCENE, app_input_only)
#define app_say FL_JOIN(SCENE, app_say)
#define app_expect FL_JOIN(SCENE, app_expect)
