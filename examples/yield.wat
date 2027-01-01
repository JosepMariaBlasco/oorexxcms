;; A thread waits for another one, and gives its turn with sched_yield each
;; time round, as the lock of malloc does. It must end at once, and say OK
(module
  (import "wasi" "thread-spawn" (func $spawn (param i32) (result i32)))
  (import "wasi_snapshot_preview1" "sched_yield" (func $yield (result i32)))
  (import "wasi_snapshot_preview1" "fd_write"
    (func $write (param i32 i32 i32 i32) (result i32)))
  (import "env" "memory" (memory 1 1 shared))
  (data (i32.const 64) "OK\n")
  (func (export "wasi_thread_start") (param i32 i32)
    (i32.atomic.store (i32.const 0) (i32.const 1)))
  (func (export "_start")
    (drop (call $spawn (i32.const 0)))
    (loop $wait
      (drop (call $yield))
      (br_if $wait (i32.eqz (i32.atomic.load (i32.const 0)))))
    (i32.store (i32.const 16) (i32.const 64))
    (i32.store (i32.const 20) (i32.const 3))
    (drop (call $write (i32.const 1) (i32.const 16) (i32.const 1)
      (i32.const 24)))))
