use std::net::{TcpStream, TcpListener};
use std::io::{Read, Write};
use std::os::fd::{IntoRawFd, FromRawFd};
use std::ffi::CString;

use wasmtime::{Caller, Linker};
use anyhow::Result;

//fn e3_sock_connect(addr: *const c_char, addr_size: i32) -> i32
pub fn e3_sock_connect<T>(mut caller: Caller<'_,T>, addr: i32, addr_size: i32) -> i32 {
    let mem = caller.get_export("memory");
    if mem.is_none() {
        println!("Memory not found");
        return -1;
    }

    let mem = mem.unwrap().into_shared_memory();
    if mem.is_none() {
        println!("Not a shared memory");
        return -1;
    }

    let mem = mem.unwrap();

    let mut data = vec![0u8; addr_size as usize];
    let buffer = mem.data();
    for i in 0..addr_size as usize {
        unsafe { data[i] = *(buffer[i + (addr as usize)].get()); }
    }

    let addr = CString::new(data);
    if addr.is_err() {
        println!("Failed to convert address to string");
        return -1;
    }

    let addr = addr.unwrap();
    let addr = addr.to_str();
    if addr.is_err() {
        println!("Failed to convert address to string");
        return -1;
    }

    let addr = String::from(addr.unwrap());

    let stream = TcpStream::connect(addr);
    if stream.is_err() {
        println!("Failed to connect to address");
        return -1;
    }
    let stream = stream.unwrap();
    stream.set_nodelay(true).unwrap();

    return stream.into_raw_fd();
}

//fn e3_sock_write(fd: i32, buf: *const u8, len: usize) -> i32;
pub fn e3_sock_write<T>(mut caller: Caller<'_,T>, fd: i32, buf: i32, len: i32) -> i32 {
    let mem = caller.get_export("memory");
    if mem.is_none() {
        println!("Memory not found");
        return -1;
    }

    let mem = mem.unwrap().into_shared_memory();
    if mem.is_none() {
        println!("Not a shared memory");
        return -1;
    }

    let mem = mem.unwrap();

    let mut data = vec![0u8; len as usize];
    let buffer = mem.data();
    for i in 0..len as usize {
        unsafe { data[i] = *(buffer[i + (buf as usize)].get()); }
    }

    let mut stream = unsafe { TcpStream::from_raw_fd(fd) };
    let result = stream.write(&data);

    // Remove the fd from the stream so it doesn't get closed when the stream goes out of scope
    let _ = stream.into_raw_fd();

    return match result {
        Ok(n) => n as i32,
        Err(_) => -1
    };
}

//fn e3_sock_read_exact(fd: i32, buf: *mut u8, len: usize) -> i32
pub fn e3_sock_read_exact<T>(mut caller: Caller<'_,T>, fd: i32, buf: i32, len: i32) -> i32 {
    let mem = caller.get_export("memory");
    if mem.is_none() {
        println!("Memory not found");
        return -1;
    }

    let mem = mem.unwrap().into_shared_memory();
    if mem.is_none() {
        println!("Not a shared memory");
        return -1;
    }
    
    let mem = mem.unwrap();

    let mut data = vec![0u8; len as usize];

    let mut stream = unsafe { TcpStream::from_raw_fd(fd) };
    let result = stream.read_exact(&mut data);

    // Remove the fd from the stream so it doesn't get closed when the stream goes out of scope
    let _ = stream.into_raw_fd();

    if result.is_err() {
        println!("Error: {}", result.err().unwrap());
        return -1;
    }

    let buffer = mem.data();
    for i in 0..len as usize {
        unsafe { *(buffer[i + (buf as usize)].get()) = data[i]; }
    }

    return 0;
}

//fn e3_sock_bind(addr: *const c_char, addr_size: i32) -> i32
pub fn e3_sock_bind<T>(mut caller: Caller<'_,T>, addr: i32, addr_size: i32) -> i32 {
    let mem = caller.get_export("memory");
    if mem.is_none() {
        println!("Memory not found");
        return -1;
    }
    let mem = mem.unwrap().into_shared_memory();
    if mem.is_none() {
        println!("Not a shared memory");
        return -1;
    }
    let mem = mem.unwrap();

    let mut data = vec![0u8; addr_size as usize];
    let buffer = mem.data();
    for i in 0..addr_size as usize {
        unsafe { data[i] = *(buffer[i + (addr as usize)].get()); }
    }

    let addr = CString::new(data);
    if addr.is_err() {
        println!("Failed to convert address to string");
        return -1;
    }

    let addr = addr.unwrap();
    let addr = addr.to_str();
    if addr.is_err() {
        println!("Failed to convert address to string");
        return -1;
    }

    let addr = String::from(addr.unwrap());

    let listener = TcpListener::bind(addr).unwrap();

    return listener.into_raw_fd();
}

//fn e3_sock_accept(fd: i32) -> i32
pub fn e3_sock_accept<T>(_caller: Caller<'_,T>, fd: i32) -> i32 {
    let listener = unsafe { TcpListener::from_raw_fd(fd) };
    let (stream, _) = listener.accept().unwrap();
    stream.set_nodelay(true).unwrap();

    // Remove the listener from the stream so it doesn't get closed when the stream goes out of scope
    let _ = listener.into_raw_fd();

    return stream.into_raw_fd();
}

//fn e3_sock_stream_close(fd: i32)
pub fn e3_sock_stream_close<T>(_caller: Caller<'_,T>, fd: i32) {
    let _ = unsafe { TcpStream::from_raw_fd(fd) };
}

//fn e3_sock_listener_close(fd: i32)
pub fn e3_sock_listener_close<T>(_caller: Caller<'_,T>, fd: i32) {
    let _ = unsafe { TcpListener::from_raw_fd(fd) };
}

pub fn add_to_linker<T: 'static>(linker: &mut Linker<T>) -> Result<()> {
    linker.func_wrap("env", "e3_sock_connect", e3_sock_connect)?;
    linker.func_wrap("env", "e3_sock_write", e3_sock_write)?;
    linker.func_wrap("env", "e3_sock_read_exact", e3_sock_read_exact)?;
    linker.func_wrap("env", "e3_sock_bind", e3_sock_bind)?;
    linker.func_wrap("env", "e3_sock_accept", e3_sock_accept)?;
    linker.func_wrap("env", "e3_sock_stream_close", e3_sock_stream_close)?;
    linker.func_wrap("env", "e3_sock_listener_close", e3_sock_listener_close)?;
    Ok(())
}