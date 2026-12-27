/* SFSTEST REX: ooRexx with the disks or directories F and G; called  */
/* by SFSTEST EXEC. It says what it finds, good or bad, and goes on   */
parse upper arg what f g dir .
if f = '' then do; say 'It is called by SFSTEST EXEC'; exit 24; end
.local~good = 0; .local~bad = 0
address command
if what = 'READONLY' then steps = 'readonly'
else steps = 'asks fileid path mixed replace binary big tree',
  'directory rename commands redirect programs classes dirname clean'
do s over steps~makeArray(' ')
  if s = '' then iterate
  say '--' s; call step s, f, g, dir
end
say .good 'good,' .bad 'bad'
exit .bad

::routine step                        -- an error ends only this one
  use arg name, f, g, dir
  signal on syntax
  signal on novalue name syntax
  p = .context~package~findRoutine(name)
  p~call(f, g, dir)
  return
syntax:
  o = condition('o')
  .local~bad = .bad + 1
  if o~code = .nil then say 'BAD' name': a condition' o~condition
  else say 'BAD' name': Error' o~code o~message
  do t over o~traceback~section(1, 3); say '    ' t; end
  return

::routine is
  use arg what, got, want
  if got == want then do
    .local~good = .good + 1; say 'good' what; return
  end
  .local~bad = .bad + 1
  say 'BAD' what': <'got'> and not <'want'>'

::routine write                       -- lines, to a new file
  use arg id, lines
  s = .Stream~new(id)
  o = s~open('write replace')
  if \o~startsWith('READY') then do; say '   open <'o'>'; return o; end
  do l over lines; s~lineOut(l); end
  return s~close

::routine read                        -- its lines, with | between them
  use arg id
  s = .Stream~new(id)
  o = s~open('read')
  if \o~startsWith('READY') then return o
  r = s~arrayIn~toString('L', '|'); s~close
  return r

::routine asks                        -- only what they are
  use arg f, g
  do m over .array~of(f, g)
    d = .File~new('/'m)
    say '  ' m 'exists' d~exists 'directory' d~isDirectory -
      'canRead' d~canRead 'canWrite' d~canWrite
    call is m 'is a directory', d~isDirectory, 1
    call is m 'can be written', d~canWrite, 1
  end

::routine fileid
  use arg f, g
  address command
  do m over .array~of(f, g)
    id = 'ZQONE DATA' m
    call is 'write' id, write(id, .array~of('one', 'two')), 'READY:'
    'STATE' id; call is 'STATE' id, rc, 0
    call is 'read' id, read(id), 'one|two'
    call is 'exists' id, stream(id, 'c', 'query exists')~word(1), 'ZQONE'
    say '   size' stream(id, 'c', 'query size') 'date' -
      stream(id, 'c', 'query datetime')
    call lineout id, 'three'; call lineout id
    call is 'append' id, read(id), 'one|two|three'
  end

::routine path
  use arg f, g
  p = '/'f'/zqtwo.data'
  call is 'write' p, write(p, .array~of('a', '', 'c')), 'READY:'
  call is 'the same, as a fileid', read('ZQTWO DATA' f), 'a||c'
  x = .File~new(p)
  call is 'exists', x~exists, 1
  call is 'length', x~length, 5
  say '   lastModified' x~lastModified
  call is 'canWrite', x~canWrite, 1

::routine mixed                       -- small letters, as they are
  use arg f
  address command
  id = 'Zqmix Data' f
  call is 'write' id, write(id, .array~of('x')), 'READY:'
  'STATE Zqmix Data' f; call is 'STATE as written', rc, 0
  'STATE ZQMIX DATA' f; call is 'STATE in capitals', rc, 28
  call is 'read', read(id), 'x'
  'ERASE' id; call is 'ERASE', rc, 0

::routine replace
  use arg f
  id = 'ZQONE DATA' f
  call is 'replace', write(id, .array~of('new')), 'READY:'
  call is 'read', read(id), 'new'

::routine binary
  use arg f
  id = 'ZQBIN BIN' f; d = xrange('00'x, 'ff'x)~copies(20)
  s = .Stream~new(id); call is 'open', s~open('write replace'), 'READY:'
  call is 'charOut', s~charOut(d), 0
  call is 'close', s~close, 'READY:'
  s = .Stream~new(id); s~open('read')
  call is 'the same', s~charIn(1, d~length) == d, 1
  s~close

::routine big                         -- 600 KB
  use arg f, g
  address command
  id = 'ZQBIG DATA' g; l = 'ABCDEFGH'~copies(9)'1234567'
  s = .Stream~new(id); call is 'open', s~open('write replace'), 'READY:'
  call time 'r'
  do i = 1 to 7680; s~lineOut(l); end
  call is 'close', s~close, 'READY:'
  n = 0; same = 1; s = .Stream~new(id); s~open('read')
  do while s~lines > 0
    if s~lineIn \== l then same = 0
    n += 1
  end
  s~close
  call is 'lines', n, 7680; call is 'the same', same, 1
  say '   seconds' time('e')
  'ERASE' id; call is 'ERASE', rc, 0

::routine tree
  use arg f, g
  call SysFileTree '/'f'/zq*', 'x.', 'FO'
  say '  ' x.0 'files:' x.~allItems~~remove(1)~toString('L', ' ')
  call is 'SysFileTree FO', x.0, 3
  call SysFileTree '/'f'/zqone.data', 'y.', 'F'; say '  ' y.1
  call SysFileTree '/'f'/*', 'z.', 'DO'; say '   directories' z.0
  call is 'SysFileExists', SysFileExists('/'f'/zqone.data'), 1

::routine directory
  use arg f, g
  l = .File~new('/'f)~list
  n = 0; do x over l; if x~upper~startsWith('ZQ') then n += 1; end
  say '  ' l~toString('L', ' ')
  call is 'files ZQ in' f, n, 3
  l = .File~new('/')~list~toString('L', ' ')
  say '   / has' l~length 'characters:' l~left(300)

::routine rename
  use arg f, g
  a = .File~new('/'f'/zqtwo.data'); b = .File~new('/'f'/zqnew.data')
  call is 'renameTo', a~renameTo(b), 1
  call is 'the old one', a~exists, 0
  call is 'the new one', read('ZQNEW DATA' f), 'a||c'
  r = SysFileCopy('/'f'/zqnew.data', '/'g'/zqnew.data')
  call is 'SysFileCopy to' g, r, 0
  r = SysFileMove('/'f'/zqnew.data', '/'g'/zqmov.data')
  say '   SysFileMove to' g':' r
  call is 'SysFileDelete', SysFileDelete('/'g'/zqnew.data'), 0
  call SysFileDelete '/'g'/zqmov.data'

::routine commands
  use arg f, g
  address command
  'COPYFILE ZQONE DATA' f 'ZQCPY DATA' g; call is 'COPYFILE', rc, 0
  call is 'what it copied', read('ZQCPY DATA' g), 'new'
  address command 'LISTFILE ZQ* *' g '(LABEL' with output stem o.
  call is 'LISTFILE', rc, 0
  do i = 1 to o.0; say '  ' o.i; end
  'EXECIO 1 DISKW ZQCPY DATA' g '(FINIS STRING more'
  call is 'EXECIO DISKW', rc, 0
  call is 'and then', read('ZQCPY DATA' g), 'new|more'

::routine redirect
  use arg f
  address command
  s = .Stream~new('ZQOUT DATA' f)
  address command 'CP QUERY USERID' with output using (s)
  s~close
  call is 'WITH OUTPUT, to a file', read('ZQOUT DATA' f)~words > 1, 1

::routine programs                    -- one that is there
  use arg f, g
  call write 'ZQPROG REX' g, .array~of('return "ran" arg(1)')
  call is 'call by its path', runIt('/'g'/zqprog.rex'), 'ran 7'
  call is 'call by its name', runIt('zqprog.rex'), 'ran 7'
::routine runIt
  use arg name
  signal on syntax
  call (name) 7
  return result
syntax: return 'Error' condition('o')~code

::routine classes
  use arg f, g
  do m over .array~of(f, g)
    d = .Minidisk~of(m)
    say '  ' d 'label' d~label 'status' d~status 'extends' d~extends -
      'files' d~files 'size' d~blockSize 'free' d~bytesFree
    call is d 'writable', d~writable, 1
  end
  c = .CMSFile~of('ZQONE DATA' f)
  say '  ' c c~recfm c~lrecl c~records c~blocks c~label c~lastModified
  call is 'records', c~records, 1
  call is 'written today', c~lastModified~standardDate, date('S')
  call is 'its disk', c~disk~mode, f
  call is 'list', .CMSFile~list('ZQONE *' f)~items, 1

::routine dirname                     -- not expected: what happens?
  use arg f, g, dir
  address command
  if dir == '-' then return
  id = 'ZQONE DATA' dir
  say '   exists <'stream(id, 'c', 'query exists')'>'
  say '   read <'read(id)'>'
  say '   lineOut' lineout('ZQDIR DATA' dir, 'x') lineout('ZQDIR DATA' dir)
  'STATE ZQDIR DATA' f; say '   STATE ZQDIR DATA' f': rc' rc

::routine clean
  use arg f, g
  address command
  do m over .array~of('A', f, g)
    do i = 1 to 30
      x = .CMSFile~list('ZQ* *' m)
      n = 0
      do y over x
        if y~type = 'CMSUT1' then iterate
        'ERASE' y; if rc = 0 then n += 1; else say '   ERASE' y': rc' rc
      end
      if n = 0 then leave
    end
  end
  call is 'nothing is left', .CMSFile~list('ZQ* *' f)~items, 0

::routine readonly
  use arg h
  address command
  d = .File~new('/'h)
  say '   exists' d~exists 'canRead' d~canRead 'canWrite' d~canWrite
  id = 'ZQRO DATA' h
  call is 'read', read(id), 'one'
  r = write('ZQNO DATA' h, .array~of('x'))
  call is 'a new file is refused', r~startsWith('READY'), 0
  'STATE ZQNO DATA' h; call is 'and is not there', rc, 28
  r = write(id, .array~of('two')); say '   replace <'r'>'
  call is 'the old one is as it was', read(id), 'one'
  say '   SysFileDelete' SysFileDelete('/'h'/zqro.data')
  'STATE' id; call is 'it is still there', rc, 0
  m = .Minidisk~of(h); say '  ' m m~status
  call is 'Minidisk, writable', m~writable, 0
::options trace off
::requires 'cmssystm.cls'
