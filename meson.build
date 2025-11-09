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

includes = include_directories('csrc', 'libs/lc0/src')

absl_log_dep = dependency('absl_log',
                          fallback: ['abseil-cpp', 'absl_log_dep'],
                          default_options : ['warning_level=0', 'cpp_std=c++20'])
absl_log_init_dep = dependency('absl_log_initialize',
                               fallback: ['abseil-cpp', 'absl_log_initialize_dep'],
                               default_options : ['warning_level=0', 'cpp_std=c++20'])
absl_flags_dep = dependency('absl_flags_parse',
                            fallback: ['abseil-cpp', 'absl_flags_parse_dep'],
                            default_options : ['warning_level=0', 'cpp_std=c++20'])
absl_time_dep = dependency('absl_time',
                           fallback: ['abseil-cpp', 'absl_time_dep'],
                           default_options : ['warning_level=0', 'cpp_std=c++20'])
absl_str_format_dep = dependency('absl_str_format',
                                 fallback: ['abseil-cpp', 'absl_str_format_dep'],
                                 default_options : ['warning_level=0', 'cpp_std=c++20'])
zlib_dep = dependency('zlib')

files = [
  'csrc/reading/tar_reader.cc',
  'csrc/reading/process_file.cc',
  'csrc/utils/gz.cc',
  'csrc/stats/stats.cc',
  'csrc/stats/collectors/chunk_size.cc',
  'csrc/stats/collectors/policy_entropy.cc',
  'csrc/stats/collectors/legal_moves.cc',
]

trainingdata_stats_files = [
  'csrc/trainingdata-stats_main.cc',
]

executable('trainingdata-stats', trainingdata_stats_files + files,
           include_directories: includes,
           dependencies: [absl_log_dep, absl_log_init_dep, absl_flags_dep,
                          absl_time_dep, absl_str_format_dep, zlib_dep])