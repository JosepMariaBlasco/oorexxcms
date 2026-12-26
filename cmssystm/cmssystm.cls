/* CMSSYSTM CLS: classes for CMS, as WINSYSTM.CLS is for Windows.  DRAFT 8.  */
/*                                                                           */
/* Copyright (c) 2026 Josep Maria Blasco. All rights reserved.               */
/* Under the Common Public License 1.0:                                      */
/* https://www.oorexx.org/license.html                                       */
/*                                                                           */
/* Nothing here reads the text of a message, which may be in any language:   */
/* what happened is told by the return code.  Answers which are data are     */
/* read by position, as the manuals give them, and a line is data only if    */
/* it has the shape of it.                                                   */
/*                                                                           */
/* What CMS answers becomes objects; what a command does by itself is not    */
/* here.  A return code that a question does not expect is error 98.900.     */
/* A fileid is taken as it is written, and only the mode is made capitals.   */

::options trace off
::options digits 20                   -- a disk has more bytes than 9 digits

/* --- for this package only: a command, and what it answered -------------- */
::class 'CMSReply'
::method cp class                     -- CP does not make capitals
  use strict arg command
  lines = .array~new
  address command 'CP' command with output using (lines)
  return self~new('CP' command, rc, lines)
/* A CMS command that can stack its answer.  What the user has in the stack  */
/* stays there: LIFO, and only what is new is taken.                         */
::method cms class
  use strict arg command, options = ''
  q = .RexxQueue~new('SESSION')
  before = q~queued
  said = .array~new
  address command command '('options 'STACK LIFO' -
    with output using (said) error using (said)
  code = rc
  lines = .array~new
  n = q~queued - before
  do i = n to 1 by -1
    lines[i] = q~pull
  end
  if code \= 0 then lines = said
  return self~new(command '('options, code, lines)

::attribute rc get
::attribute lines get                 -- data by its position; never a message
::method init
  expose command rc lines
  use strict arg command, rc, lines
::method fail                         -- an rc that nobody expected
  expose command rc lines
  text = '"'command'" gave return code' rc
  if lines~items > 0 then text = text'. It said:' lines[1]~strip
  raise syntax 98.900 array (text)

/* --- files ---------------------------------------------------------------- */
/* What LISTFILE knows of a file, when it was asked: only data.  To do        */
/* something with it there are the commands of CMS, "ERASE" f.                */
::class 'CMSFile' public
/* .CMSFile~list('* REX A'): those which are there; none, an empty array      */
::method list class
  use strict arg pattern = '* * A'
  parse value self~split(pattern) with n t m
  r = .CMSReply~cms('LISTFILE' n t m, 'LABEL ISODATE')
  if r~rc = 24 then                   -- an older CMS: it has no ISODATE
    r = .CMSReply~cms('LISTFILE' n t m, 'LABEL')
  files = .array~new
  select case r~rc
    when 0 then
      do line over r~lines
        files~append(self~new(line))
      end
    when 28, 36 then nop              -- no such file; the disk is not there
    otherwise r~fail
  end
  return files
::method of class                     -- the first that there is, or .nil
  use strict arg id
  found = self~list(id)
  if found~items = 0 then return .nil
  return found[1]
::method split class                  -- fn ft fm, and * if there is no mode
  use strict arg id
  if id~words < 2 | id~words > 3 then
    raise syntax 93.900 array ('A fileid is a name, a type and a mode:' id)
  mode = id~word(3)~upper
  if mode == '' then mode = '*'
  return id~word(1) id~word(2) mode

::attribute name get
::attribute type get
::attribute mode get
::attribute recfm get
::attribute lrecl get
::attribute records get
::attribute blocks get
::attribute label get
::method init
  expose name type mode recfm lrecl records blocks day time label
  use strict arg line
  parse var line name type mode recfm lrecl records blocks day time label .
::method string
  expose name type mode
  return name type mode
::method lastModified                 -- a DateTime
  expose day time
  if day~pos('/') > 0 then d = date('S', day, 'U')
  else d = day~changeStr('-', '')
  parse value time':0' with h ':' m ':' s ':' .
  return .DateTime~fromStandardDate(d)~addHours(h)~addMinutes(m)~addSeconds(s)
::method disk                         -- its Minidisk
  expose mode
  return .Minidisk~of(mode~left(1))

/* --- disks ---------------------------------------------------------------- */
::class 'Minidisk' public
/* label vdev m stat cyl type blksize files used-(%) left total               */
::method accessed class               -- all, in the order of search
  r = .CMSReply~cms('QUERY DISK *')
  if r~rc \= 0 then r~fail
  disks = .array~new
  do i = 2 to r~lines~items           -- the first one is the heading
    disks~append(self~new(r~lines[i]))
  end
  return disks
::method of class                     -- .Minidisk~of('A'), or .nil
  use strict arg mode
  mode = mode~upper
  if mode~length \= 1 | \mode~dataType('U') then
    raise syntax 93.900 array ('A disk is a letter:' mode)
  -- QUERY DISK of one which is not there gives 0, and says it only in words
  address command 'STATE * *' mode
  if rc = 36 then return .nil
  r = .CMSReply~cms('QUERY DISK' mode)
  if r~rc \= 0 | r~lines~items < 2 then r~fail
  return self~new(r~lines[2])

::attribute label get
::attribute address get               -- DIR if it is a directory of SFS
::attribute status get                -- R/W or R/O, as CMS writes it
::method init
  expose label address modes status numbers
  use strict arg line
  parse var line label address modes status numbers
::method string
  return 'Disk' self~mode '('self~address')'
::method mode
  expose modes
  return modes~left(1)
::method extends                      -- the S of Y/S, or .nil
  expose modes
  parse var modes . '/' parent
  if parent == '' then return .nil
  return parent
::method writable
  expose status
  return status == 'R/W'
::method number private               -- .nil if it is not one: SFS, OS, DOS
  expose numbers
  use strict arg n
  parse value numbers~word(n) with value '-' .
  if value~dataType('W') then return value
  return .nil
::method cylinders;   return self~number(1)
::method blockSize;   return self~number(3)
::method files;       return self~number(4)
::method blocksUsed;  return self~number(5)
::method blocksFree;  return self~number(6)
::method blocksTotal; return self~number(7)
::method bytesFree
  if self~blocksFree = .nil | self~blockSize = .nil then return .nil
  return self~blocksFree * self~blockSize
::method list                         -- .Minidisk~of('A')~list('* REX')
  use strict arg pattern = '* *'
  return .CMSFile~list(pattern self~mode)

/* --- the reader ----------------------------------------------------------- */
::class 'Reader' public
/* origin file class dev records copies hold mm/dd hh:mm:ss name type dist    */
::method files class
  r = .CMSReply~cp('QUERY READER ALL')
  if r~rc \= 0 then r~fail
  files = .array~new
  do line over r~lines                -- no files is 0 too: look at the shape
    if line~word(2)~dataType('W'), line~word(5)~dataType('W'), -
       line~word(8)~verify('0123456789/') = 0 then
      files~append(.SpoolFile~new(line))
  end
  return files

::class 'SpoolFile' public
::attribute origin get
::attribute id get
::attribute class get
::attribute records get
::attribute name get                  -- they may be empty
::attribute type get
::method init
  expose origin id class records name type
  use strict arg line
  parse var line origin id class . records . . . . rest
  name = ''; type = ''
  if rest~words > 1 then name = rest~word(1)
  if rest~words > 2 then type = rest~word(2)
  records = records + 0
::method string
  return 'Spool file' self~id 'from' self~origin
/* Cards, to a file.  28 if it is already there, as COPYFILE.  A file made    */
/* with DISK DUMP or SENDFILE is not cards: DISK LOAD, RECEIVE.              */
::method receive
  use strict arg fileid, replace = .false
  parse value .CMSFile~split(fileid) with n t m
  if m == '*' then m = 'A'
  if \replace, .CMSFile~of(n t m) \= .nil then return 28
  code = .CMSReply~cp('ORDER READER' self~id)~rc
  if code \= 0 then return code
  said = .array~new
  address command 'READCARD' n t m -
    with output using (said) error using (said)
  if rc \= 0 then return rc
  -- PUNCH puts a card :READ before the file, and READCARD, when it is given
  -- a name, takes it as one more record
  file = .Stream~new(n t m)
  first = file~lineIn
  file~close
  if \first~startsWith(':READ ') then return 0
  address command 'COPYFILE' n t m '(FROM 2 REPLACE' -
    with output using (said) error using (said)
  return rc

/* --- functions of the REXX of CMS which ooRexx does not have -------------- */
/* FIND, INDEX and JUSTIFY are built in there; DIAG, DIAGRC and STORAGE are   */
/* external functions of VM.  A ::ROUTINE of the program goes before these.   */
::routine find public                 -- (string, phrase): not as wordPos
  use strict arg string, phrase
  return wordPos(phrase, string)

::routine index public                -- (haystack, needle, start)
  use strict arg haystack, needle, start = 1
  return pos(needle, haystack, start)

::routine justify public
  use strict arg string, length, pad = ' '
  if \length~dataType('W') | length < 0 then
    raise syntax 93.906 array (2, length)
  if pad~length \= 1 then raise syntax 93.922 array (3, pad)
  string = string~space
  if string~length > length then string = string~left(length)~strip('T')
  gaps = string~words - 1
  if gaps < 1 then return string~left(length, pad)
  extra = length - string~length
  each = extra % gaps
  more = extra // gaps                -- these gaps get one more: not the
  turn = gaps % 2                     -- first ones, but spread, as in CMS
  out = .MutableBuffer~new(string~word(1))
  do i = 1 to gaps
    turn += more
    one = turn >= gaps
    if one then turn -= gaps
    out~append(pad~copies(1 + each + one), string~word(i + 1))
  end
  return out~string

/* Only code 8, a command for CP.  It goes as it is written; there can be    */
/* more than one, with '15'x between them.  '15'x ends each line of the      */
/* answer.                                                                   */
::routine diag public
  use strict arg code, command, size = 4096
  return diag8(code, command, size)~answer

/* The same, after 16 characters: 1 to 9, the return code; 11, the condition */
/* code, which is 1 if the answer did not fit                                */
::routine diagrc public
  use strict arg code, command, size = 4096
  d = diag8(code, command, size)
  return right(d~rc, 9) d~cc'     'd~answer

::routine diag8
  use strict arg code, command, size
  if code~strip~strip('T', '?')~strip('L', '0') \== '8' then
    raise syntax 98.900 array ('DIAG' code 'is not here: only 8, for CP')
  if \size~dataType('W') | size < 0 then raise syntax 93.906 array (3, size)
  d = .directory~new
  d~rc = 0; d~cc = 0; d~answer = ''
  if size = 0 then return d           -- then CP is not called
  out = .MutableBuffer~new
  do one over command~makeArray('15'x)
    r = .CMSReply~cp(one)
    d~rc = r~rc
    do line over r~lines
      out~append(line, '15'x)
    end
  end
  d~answer = out~string
  if d~answer~length > size then do
    d~cc = 1                          -- as REXX370: then there is no answer,
    d~rc = 0                          -- and the return code is 0
    d~answer = ''
  end
  return d

::routine storage public              -- the size of the machine, in hexadecimal
  use strict arg                      -- to read or change it: not here
  r = .CMSReply~cp('QUERY VIRTUAL STORAGE')
  if r~rc \= 0 then r~fail
  do w over r~lines~toString~makeArray(' ')   -- a number, and its K, M or G
    n = w~left(max(w~length - 1, 0))
    p = 'KMG'~pos(w~right(1))
    if n~dataType('W'), p > 0 then return (n * 1024 ** p)~d2x
  end
  r~fail
