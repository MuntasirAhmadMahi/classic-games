project('games', 'c', version: '0.1', default_options: ['c_std=c11'])

raylib = dependency('raylib')
add_project_dependencies([raylib], language: 'c')

if build_machine.system() == 'linux'
    add_project_link_arguments(['-lX11', '-lm'], language: 'c')
endif

executable('snake', ['src/snake.c'])
executable('tetris', ['src/tetris.c'])
executable('pong', ['src/pong.c'], include_directories: ['include'])
