;; wasm-tools parse -o threads.wasm threads.wat
;; Three threads add 1000 each to the same number, with a lock; each one says so
;; when it finishes, and the main one waits for all of them.
(module
  (import "wasi_snapshot_preview1" "fd_write" (func $write (param i32 i32 i32 i32) (result i32)))
  (import "wasi" "thread-spawn" (func $spawn (param i32) (result i32)))
  (memory (export "memory") 1 4 shared)
  (global $me (mut i32) (i32.const 0))              ;; each thread, its own
  (data (i32.const 100) "Thread   end\n")
  (data (i32.const 120) "Sum:  0000\n")
  ;; 0 lock, 4 number, 8 how many have finished, 16 iovec, 24 written
  (func $lock
    (loop $l
      (if (i32.atomic.rmw.cmpxchg (i32.const 0) (i32.const 0) (i32.const 1))
        (then (drop (memory.atomic.wait32 (i32.const 0) (i32.const 1) (i64.const -1))) (br $l)))))
  (func $unlock
    (i32.atomic.store (i32.const 0) (i32.const 0))
    (drop (memory.atomic.notify (i32.const 0) (i32.const 1))))
  (func $say (param $p i32) (param $n i32)
    (i32.store (i32.const 16) (local.get $p)) (i32.store (i32.const 20) (local.get $n))
    (drop (call $write (i32.const 1) (i32.const 16) (i32.const 1) (i32.const 24))))
  (func (export "wasi_thread_start") (param $tid i32) (param $arg i32) (local $i i32) (local $v i32)
    (global.set $me (local.get $arg))
    (loop $l
      (call $lock)
      (local.set $v (i32.load (i32.const 4)))
      (loop $slow (local.set $i (i32.add (local.get $i) (i32.const 1)))   ;; time to be interrupted
        (br_if $slow (i32.and (local.get $i) (i32.const 7))))
      (i32.store (i32.const 4) (i32.add (local.get $v) (i32.const 1)))
      (call $unlock)
      (br_if $l (i32.lt_u (local.get $i) (i32.const 8000))))
    (call $lock)
    (i32.store8 (i32.const 107) (i32.add (i32.const 48) (global.get $me)))
    (call $say (i32.const 100) (i32.const 13))
    (call $unlock)
    (drop (i32.atomic.rmw.add (i32.const 8) (i32.const 1)))
    (drop (memory.atomic.notify (i32.const 8) (i32.const 1))))
  (func (export "_start") (local $i i32) (local $v i32) (local $p i32)
    (loop $s
      (local.set $i (i32.add (local.get $i) (i32.const 1)))
      (if (i32.lt_s (call $spawn (local.get $i)) (i32.const 0)) (then (unreachable)))
      (br_if $s (i32.lt_u (local.get $i) (i32.const 3))))
    (block $done (loop $w
      (local.set $v (i32.atomic.load (i32.const 8)))
      (br_if $done (i32.eq (local.get $v) (i32.const 3)))
      (drop (memory.atomic.wait32 (i32.const 8) (local.get $v) (i64.const -1)))
      (br $w)))
    (local.set $v (i32.load (i32.const 4))) (local.set $p (i32.const 129))
    (loop $d
      (i32.store8 (local.get $p) (i32.add (i32.const 48) (i32.rem_u (local.get $v) (i32.const 10))))
      (local.set $v (i32.div_u (local.get $v) (i32.const 10)))
      (local.set $p (i32.sub (local.get $p) (i32.const 1)))
      (br_if $d (i32.gt_u (local.get $p) (i32.const 125))))
    (call $say (i32.const 120) (i32.const 11))))
