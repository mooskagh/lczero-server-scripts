project(
  'lczero-training',
  'cpp',
  version : '0.1',
  meson_version : '>= 1.3.0',
  default_options : [
    'warning_level=3',
    'cpp_std=c++20',
    'werror=true',
  ],
)

cpp_compiler = meson.get_compiler('cpp')
if cpp_compiler.get_id() == 'clang'
  add_project_arguments('-Wno-nullability-extension', language : 'cpp')
endif

includes = include_directories('csrc')

absl_dep = dependency('absl_log',
                      fallback: ['abseil-cpp', 'absl_log_dep'],
                      default_options : ['warning_level=0', 'cpp_std=c++20'])

files = [
  'csrc/reading/tar_reader.cc',
]

trainingdata_stats_files = [
  'csrc/trainingdata-stats_main.cc',
]

executable('trainingdata-stats', trainingdata_stats_files + files,
           include_directories: includes, dependencies: absl_dep)