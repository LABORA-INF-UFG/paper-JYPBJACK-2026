use std::sync::Arc;

use wasmtime::{Result, Engine, Store, Module, Linker};
use wasi_common::{self, WasiCtx};
use wasi_common::sync::WasiCtxBuilder;
use wasmtime_wasi_threads::{self, WasiThreadsCtx};

use wasmtime_socket;

#[derive(Clone)]
struct ThreadCtx {
    preview1: Option<WasiCtx>,
    wasi_threads: Option<Arc<WasiThreadsCtx<ThreadCtx>>>,
}

fn main() -> Result<()> {
    let args = std::env::args().skip(1).collect::<Vec<_>>();

    if args.is_empty() {
        eprintln!("Usage: {} <WASM file>", std::env::args().next().unwrap());
        std::process::exit(1);
    }

    let engine = Engine::default();
    let module = Module::from_file(&engine, &args[0])?;

    let mut builder = WasiCtxBuilder::new();
    let ctx = builder.inherit_stdio().build();

    let thr_ctx = ThreadCtx {
        preview1: Some(ctx),
        wasi_threads: None,
    };

    let mut linker: Linker<ThreadCtx> = Linker::new(&engine);
    let mut store = Store::new(&engine, thr_ctx);

    wasi_common::sync::add_to_linker(&mut linker, |t| {
        t.preview1.as_mut().unwrap()
    })?;

    wasmtime_socket::add_to_linker(&mut linker)?;

    wasmtime_wasi_threads::add_to_linker(&mut linker, &store, &module, |t| {
        t.wasi_threads.as_mut().unwrap()
    })?;

    store.data_mut().wasi_threads = Some(Arc::new(WasiThreadsCtx::new(
        module.clone(), 
        Arc::new(linker.clone()),
    )?));

    let pre = linker.instantiate_pre(&module)?;
    let instance = pre.instantiate(&mut store)?;

    let func = instance.get_typed_func::<(), ()>(&mut store, "_start")?;
    func.call(&mut store, ())?;

    Ok(())
}
