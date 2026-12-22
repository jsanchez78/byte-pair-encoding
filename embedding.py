import time

import numpy as np

# LLM shape
VOCAB_SZ = 10_000
HIDDEN_DIM = 512
OUT_DIM = 512

rng = np.random.default_rng(42)

# Embedding table: 2D matrix 
E = rng.standard_normal(
    (VOCAB_SZ, HIDDEN_DIM),
    dtype=np.float32
)

# Fake token IDS 
token_ids = [42, 1337, 7, 999, 256]

# Embedding lookup
embeddings = E[token_ids]

x = embeddings[-1]

# Projection weight matrix 
W = rng.standard_normal(
    (OUT_DIM, HIDDEN_DIM),
    dtype=np.float32
)

W_py = W.tolist()
x_py = x.tolist()

def gemv_naive(W_rows, vec):
    res = []
    for row in W_rows:
        acc = 0.0 
        for w, v in zip(row, vec):
            acc += w * v 
        res.append(acc)
    return res 

def gemv_numpy(W_mat, vec):
    return W_mat @ vec


def bench(fn, runs=50):
    fn()  # warmup
    t0 = time.perf_counter()
    for _ in range(runs):
        fn()
    return (time.perf_counter() - t0) / runs * 1000  # ms/call


if __name__ == "__main__":
    y_naive = gemv_naive(W_py, x_py)
    y_numpy = gemv_numpy(W, x)
    assert np.allclose(y_naive, y_numpy, atol=1e-4), "Outputs don't match!"

    t_naive = bench(lambda: gemv_naive(W_py, x_py), runs=20)
    t_numpy = bench(lambda: gemv_numpy(W, x), runs=500)

    print(f"E shape:          {E.shape}")
    print(f"embeddings shape: {embeddings.shape}")
    print(f"output shape:     {y_numpy.shape}")
    print(f"Naive Python:     {t_naive:.3f} ms")
    print(f"NumPy GEMV:       {t_numpy:.4f} ms")
    print(f"Speedup:          {t_naive / t_numpy:.0f}x faster") 


