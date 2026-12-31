// Godot 4.4, standard precision, 64-bit. The GDScript worker owns the engine lock.
#include "gdextension_interface.h"
#include <string.h>
#include "kt.h"
extern int voice_render(const char *, uint32_t, kt_sink, void *);
typedef uint64_t Variant[4];
typedef uint64_t Name;
static Name klass, parent, method, resize, invoke, empty;
static GDExtensionClassLibraryPtr library;
static GDExtensionInterfaceGetProcAddress get;
#define API(T, n) static GDExtensionInterface##T n
API(VariantCall, call);
API(VariantDestroy, drop);
API(VariantConstruct, construct);
API(VariantGetType, type);
API(GetVariantFromTypeConstructor, box);
API(GetVariantToTypeConstructor, unbox);
API(PackedByteArrayOperatorIndex, bytes);
API(VariantGetPtrDestructor, destructor);
#define INT GDEXTENSION_VARIANT_TYPE_INT
#define BYTES GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY
#define LOAD(T, s) ((GDExtensionInterface##T)get(s))

static void send_pcm(const int16_t *pcm, int n, void *user) {
    Variant a, len, ignored;
    GDExtensionCallError error;
    int64_t size = n * 2;
    box(INT)(len, &size);
    construct(BYTES, a, NULL, 0, &error);
    GDExtensionConstVariantPtr arg = len;
    call(a, &resize, &arg, 1, ignored, &error);
    drop(ignored);
    drop(len);
    uint64_t buffer[2];
    unbox(BYTES)(buffer, a);
    drop(a);
    memcpy(bytes(buffer, 0), pcm, size);
    box(BYTES)(a, buffer);
    destructor(BYTES)(buffer);
    arg = a;
    call(user, &invoke, &arg, 1, ignored, &error);
    drop(ignored);
    drop(a);
}

static void render(void *data, void *instance, const GDExtensionConstVariantPtr *args,
                   GDExtensionInt n, GDExtensionVariantPtr result, GDExtensionCallError *error) {
    int64_t status = -1, seed;
    error->error = GDEXTENSION_CALL_OK;
    if (n == 3 && type(args[0]) == GDEXTENSION_VARIANT_TYPE_STRING &&
        type(args[1]) == INT && type(args[2]) == GDEXTENSION_VARIANT_TYPE_CALLABLE) {
        uint64_t str;
        unbox(GDEXTENSION_VARIANT_TYPE_STRING)(&str, (void *)args[0]);
        unbox(INT)(&seed, (void *)args[1]);
        GDExtensionInterfaceStringToUtf8Chars utf8 = LOAD(StringToUtf8Chars,"string_to_utf8_chars");
        int64_t count = utf8(&str, NULL, 0);
        char *text = LOAD(MemAlloc,"mem_alloc")(count + 1);
        if (text) {
            utf8(&str, text, count);
            text[count] = 0;
            status = voice_render(text, (uint32_t)seed, send_pcm, (void *)args[2]);
            LOAD(MemFree,"mem_free")(text);
        }
        destructor(GDEXTENSION_VARIANT_TYPE_STRING)(&str);
    }
    box(INT)(result, &status);
}
static void start(void *unused, GDExtensionInitializationLevel level) {
    if (level != GDEXTENSION_INITIALIZATION_SCENE) return;
    call = LOAD(VariantCall,"variant_call");
    drop = LOAD(VariantDestroy,"variant_destroy");
    construct = LOAD(VariantConstruct,"variant_construct");
    type = LOAD(VariantGetType,"variant_get_type");
    box = LOAD(GetVariantFromTypeConstructor,"get_variant_from_type_constructor");
    unbox = LOAD(GetVariantToTypeConstructor,"get_variant_to_type_constructor");
    bytes = LOAD(PackedByteArrayOperatorIndex,"packed_byte_array_operator_index");
    destructor = LOAD(VariantGetPtrDestructor,"variant_get_ptr_destructor");
    GDExtensionInterfaceStringNameNewWithUtf8Chars name = LOAD(StringNameNewWithUtf8Chars,"string_name_new_with_utf8_chars");
    name(&klass,"KantiCore"); name(&parent,"RefCounted"); name(&method,"render");
    name(&resize,"resize"); name(&invoke,"call"); name(&empty,"");
    GDExtensionClassCreationInfo4 info = {.is_abstract=1, .is_exposed=1};
    LOAD(ClassdbRegisterExtensionClass4,"classdb_register_extension_class4")(library,&klass,&parent,&info);
    uint64_t hint = 0;
    GDExtensionPropertyInfo ret = {.type=INT, .name=&empty, .class_name=&empty, .hint_string=&hint, .usage=6};
    GDExtensionClassMethodInfo fn = {
        .name=&method, .call_func=render, .has_return_value=1, .return_value_info=&ret,
        .method_flags=GDEXTENSION_METHOD_FLAG_NORMAL|GDEXTENSION_METHOD_FLAG_STATIC|GDEXTENSION_METHOD_FLAG_VARARG
    };
    LOAD(ClassdbRegisterExtensionClassMethod,"classdb_register_extension_class_method")(library,&klass,&fn);
}
static void stop(void *unused, GDExtensionInitializationLevel level) {
    if (level != GDEXTENSION_INITIALIZATION_SCENE) return;
    LOAD(ClassdbUnregisterExtensionClass,"classdb_unregister_extension_class")(library,&klass);
    Name *names[] = {&klass,&parent,&method,&resize,&invoke,&empty};
    for (int i=0;i<6;i++) destructor(GDEXTENSION_VARIANT_TYPE_STRING_NAME)(names[i]);
}
#ifdef _WIN32
__declspec(dllexport)
#else
__attribute__((visibility("default")))
#endif
GDExtensionBool kanti_entry(GDExtensionInterfaceGetProcAddress proc,
    GDExtensionClassLibraryPtr lib, GDExtensionInitialization *init) {
    library=lib; get=proc;
    init->minimum_initialization_level=GDEXTENSION_INITIALIZATION_SCENE;
    init->initialize=start; init->deinitialize=stop; init->userdata=NULL;
    return 1;
}
