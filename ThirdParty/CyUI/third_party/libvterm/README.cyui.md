# libvterm

The MIT-licensed libvterm sources and headers come from [Vim's libvterm tree](https://github.com/vim/vim/tree/12b8ca12d0cfa252cbd344bbf4dd1f547df0abd1/src/libvterm), pinned at commit `12b8ca12d0cfa252cbd344bbf4dd1f547df0abd1`. CyUI uses this copy for its MSVC compatibility and VT emulation. The library is built only with the Terminal module. See `LICENSE`.

Local changes, all in the resize code of `src/screen.c`. Keep them when updating the sources; `tests/terminal.cpp` covers them.

- When the first visible row continues a wrapped line, `resize_buffer()` no longer reads before the buffer.
- A wrapped line that does not fit goes to the scrollback as a whole.
- The cursor below a line as wide as the screen stays on its own line.
- While the alternate screen is active, the primary screen sends its own rows to the scrollback, and its saved cursor follows its content.
