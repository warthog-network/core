e = executable('custom_float', [
  './custom_float.cpp',
  '../shared/src/block/header/custom_float.cpp',
  ],
  include_directories:['./' ,include_thirdparty]
  )
test('Custom float operations',e)

funds_test = executable('funds', [
  './funds.cpp',
  '../shared/src/general/funds.cpp',
  ],
  include_directories:['./' ,include_thirdparty],
  dependencies: [json_dep],
  )
test('Funds parsing', funds_test)

