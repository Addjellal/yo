% Ctrl+C pendant la boucle du solveur en C++ (SimulinkPas.cpp) : un seul appel
% y fait le milliard de pas de cette simulation, dont rien ne se relève avant
% la fin. Le signal part de cette session même, qui l'attend donc toujours.
m = new_system('infini');
m = add_block(m, 'sine', 's');
m = add_block(m, 'integrator', 'x');
m = add_block(m, 'terminator', 'f');
m = add_line(add_line(m, 's', 'x'), 'x', 'f');
etat = 'avant';
system('(sleep 2; kill -INT $PPID) > /dev/null 2>&1 &');
sim(m, 'StopTime', 1e7, 'Solver', 'ode45', 'MaxStep', 0.01, 'OutputOption', 'SpecifiedOutputTimes', 'OutputTimes', [0 1]); etat = 'finie';
r = sim(m, 'StopTime', 1);
fprintf('simulation interrompue : %s, puis %g\n', etat, r.tout(end));
