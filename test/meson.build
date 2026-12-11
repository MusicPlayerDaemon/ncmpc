if not mini
  executable(
    'run_hscroll',
    'run_hscroll.cxx',
    objects: ncmpc.extract_objects(
      'src/BasicMarquee.cxx',
    ),
    include_directories: inc,
    dependencies: [
      util_dep,
      fmt_dep,
    ],
  )
endif

gtest = dependency('gtest', main: true,
                   include_type: 'system',
                   disabler: true,
                   required: get_option('test'))

test(
  'TestStrfSong',
  executable(
    'TestStrfSong',
    'TestStrfSong.cxx',
    objects: ncmpc.extract_objects(
      'src/strfsong.cxx',
      'src/charset.cxx',
    ),
    include_directories: inc,
    dependencies: [
      gtest,
      util_dep,
      time_dep,
      fmt_dep,
      libmpdclient_dep,
    ],
  ),
)

subdir('util')
subdir('co')
