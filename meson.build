project('LodeChat', 'cpp',
    version : '1.0.0',
    meson_version : '>=1.1.0',
    default_options : [
        'cpp_std=c++20',
        'buildtype=release',
        'warning_level=3',
    ],
)

# ───────── Linker selection (mold with graceful fallback) ─────────
linker = get_option('linker')
mold = find_program('mold', required : false)

if linker == 'mold'
    if not mold.found()
        error('LODECHAT_LINKER=mold requested, but mold was not found. ' +
              'Install mold or configure with -Dlinker=default.')
    endif
    add_project_link_arguments('-fuse-ld=mold', language : 'cpp')
elif linker == 'auto' and mold.found() and host_machine.system() != 'darwin' and host_machine.system() != 'windows'
    add_project_link_arguments('-fuse-ld=mold', language : 'cpp')
endif

# ───────── Dependencies ─────────
threads_dep = dependency('threads')
openssl_dep = dependency('openssl')
fmt_dep = dependency('fmt', required : false)

config_deps = [threads_dep]
if fmt_dep.found()
    config_deps += fmt_dep
endif

# ───────── Targets ─────────
chat_deps = [threads_dep, openssl_dep] + config_deps
chat_args = []

# GNU readline (line editing, history, completion); optional on non-Windows.
readline_dep = dependency('readline', required : get_option('readline'))
if readline_dep.found()
    chat_deps += readline_dep
    chat_args += '-DLODECHAT_HAVE_READLINE=1'
endif

include_dirs = include_directories('include')

executable('LodeChat',
    'src/main.cpp',
    include_directories : include_dirs,
    dependencies : chat_deps,
    cpp_args : chat_args,
)

# config_tool only needs json + spdlog (header-only), no OpenSSL.
executable('config_tool',
    'src/config_tool.cpp',
    include_directories : include_dirs,
    dependencies : config_deps,
)
