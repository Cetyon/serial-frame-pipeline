# Ring Buffer

## Purpose

This buffer stores bytes until the parser processes them. It decouples producer and consumer and in the future will allow re-examining stored bytes in case of checksum failure for resyncing.


## Design decisions

- **Capacity**: fixed at compile time, as a template `<T, N>` with `std::array`. This avoids dynamic memory allocation. 

- **N must be power of two**: N must be a power of two so that index wraparound stays aligned with buffer wraparound (N divides $2^{64}$). It is checked with `static_assert` (excluding `N==0`). 

- **Full and empty**: Only increasing indexes, `size = head - tail`, using `std::size_t`. In the future head will be managed by a producer and tail by a consumer. This approach also allows using N elements instead of the N-1 allowed by the one always empty index. 

- **Full policy**: `push` returns `false` and the overflow counter increases. Overwriting is avoided because in the future older bytes will be needed for resyncing.

- **`pop` when empty**: returns `std::nullopt`.

- **Header-only**: It is a class template and the compiler needs to see the whole implementation in the translation unit that is using it. 

## API

| Function | Description | Return | Complexity |
|----------|-------------|--------|------------|
| `push(T)`| push an element to the ring buffer and increase head index | `bool`| O(1)|
| `pop()`| return the oldest element in the ring buffer and increase tail index | `std::optional<T>`| O(1)|
| `size()`| return the number of elements stored in the buffer | `std::size_t`| O(1)|
| `empty()`| check if the buffer is empty | `bool`| O(1)|
| `full()`| check if the buffer is full | `bool`| O(1)|
| `capacity()`| return buffer capacity |`std::size_t`| O(1)|
| `overflowCount()`| return overflow counter |`std::size_t`| O(1)|

<!-- | `peek`| return the value of the byte in a chosen index of the ring buffer  |`std::optional<T>`| O(1)| -->

## Invariants

- `0 ≤ head - tail ≤ N`
- FIFO

These are verified by the unit tests.

## Thread safety

Not thread-safe. Stage 3 will add synchronization.

## Future work

- `peek(i)` to check again old bytes after a checksum failure.
- Develop a lock-free version for one consumer and one producer. 

