#!/usr/bin/env python3
"""Exercise Gladio against the unchanged native Ludashi Xserver over Unix sockets."""
import array,os,pathlib,select,socket,subprocess,sys,tempfile,threading
server,test,library=sys.argv[1:]
standard=pathlib.Path('/tmp/.X11-unix');standard.mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(prefix='gladio-x11-') as tmp:
    listener=socket.socket(socket.AF_UNIX)
    for number in range(1000+os.getpid()%40000,60000):
        stdpath=standard/f'X{number}'
        try:listener.bind(str(stdpath));break
        except OSError:continue
    else:raise RuntimeError('No free local X11 display')
    listener.listen(16);listener.settimeout(.2)
    channel,child=socket.socketpair();stop=threading.Event()
    with open(pathlib.Path(tmp)/'server.log','w+') as log:
        process=subprocess.Popen([server,str(child.fileno())],pass_fds=[child.fileno()],stdout=subprocess.PIPE,stderr=log,
            env=dict(os.environ,LUDASHI_HOST_FENCE_DELAY_MS='10',LUDASHI_HOST_TRACE_SCENE='1'))
        child.close()
        def bridge():
            while not stop.is_set():
                try:conn,_=listener.accept()
                except socket.timeout:continue
                except OSError:return
                try:channel.sendmsg([b'c'],[(socket.SOL_SOCKET,socket.SCM_RIGHTS,array.array('i',[conn.fileno()]))])
                except OSError:return
                finally:conn.close()
        thread=threading.Thread(target=bridge,daemon=True)
        try:
            assert select.select([process.stdout],[],[],10)[0], 'Xserver startup timeout'
            assert process.stdout.readline().strip()==b'ready'
            thread.start()
            env=dict(os.environ,DISPLAY=f':{number}',GLADIO_X11_SOCKET=str(stdpath),EGL_PLATFORM='surfaceless',LIBGL_ALWAYS_SOFTWARE='1')
            profile_test=bool(os.environ.get('GLADIO_TEST_SWAP_PROFILE'))
            result=subprocess.run([test,library],env=env,timeout=45,
                stdout=subprocess.PIPE if profile_test else None,
                stderr=subprocess.STDOUT if profile_test else None, text=profile_test)
            if profile_test:
                import re
                output=result.stdout
                assert 'GladioSwapCost stage=egl_fence' in output or 'GladioSwapCost stage=gl_finish' in output
                groups=re.split(r'GladioProfile ',output)[1:]
                assert groups, 'No completed profile interval'
                for group in groups:
                    total=float(re.search(r'swap_cpu_ms=([0-9.]+)',group)[1])
                    costs=re.findall(r'GladioSwapCost stage=(\w+) avg_ms=([0-9.]+) max_ms=([0-9.]+)',group)
                    assert costs
                    assert sum(float(avg) for _,avg,_ in costs) <= total + .02
                    assert all(float(maximum)+.001 >= float(avg) for _,avg,maximum in costs)
                print(output)
            log.flush();log.seek(0);trace=log.read()
            if result.returncode:print(trace[-12000:],file=sys.stderr)
            assert result.returncode==0
            assert 'HostScene serial=' in trace, 'No imported AHB frame reached the server renderer'
        finally:
            stop.set();listener.close()
            if thread.is_alive():thread.join(1)
            stdpath.unlink(missing_ok=True);channel.close();process.terminate();process.wait(timeout=10)
