function regler_sim(mode)
%REGLER_SIM  Simulation des Abstandsreglers (Zustandsrueckfuehrung, 3-facher Pol)
%
%   regler_sim              startet das interaktive Fenster
%   regler_sim('selftest')  rechnet die drei Szenarien ohne Fenster durch

%   Modell (Zustaende x = [d; v_ist; v_soll], Einheiten mm, mm/s, mm/s^2):
%       d'      = v_H - v_ist
%       v_ist'  = (v_soll - v_ist) / T
%       v_soll' = a_soll
%       a_soll  = -k1*(d - d_soll) - k2*v_ist - k3*v_soll + kff*v_H
%       d_soll  = d_0 + h*v_soll

%   Polvorgabe: dreifacher Pol bei -p, L = k1, kff = k2 + k3
%       k1 = -p^3*T
%       k3 = 3p - 1/T + k1*h
%       k2 = 3p^2*T + k1*h - k3

%   "mit Aufschaltung" nutzt die tatsaechliche Hindernisgeschwindigkeit
%   (idealer Schaetzer), "ohne Aufschaltung" setzt kff = 0.
%   Die Totzeit verzoegert nur die Abstandsmessung d (Ultraschall + Filter).
%   Sie ist in der Polberechnung NICHT enthalten und zeigt, wie viel Reserve
%   der Entwurf gegenueber der Realitaet hat.

if nargin > 0 && strcmp(mode, 'selftest')
    selftest();
    return;
end

P0 = default_params();

fig = figure('Name', 'Abstandsregler', 'NumberTitle', 'off', ...
             'Units', 'normalized', 'Position', [0.05 0.08 0.90 0.84]);

H.ax1 = axes('Parent', fig, 'Position', [0.07 0.72 0.56 0.23]);
H.ax2 = axes('Parent', fig, 'Position', [0.07 0.40 0.56 0.23]);
H.ax3 = axes('Parent', fig, 'Position', [0.07 0.08 0.56 0.23]);

cb = @(src, evt) update(fig);

H.sT  = make_slider(fig, 'T [s]',        0.92,  0.05, 1.5, P0.T,       '%.2f', cb);
H.sp  = make_slider(fig, 'p [rad/s]',    0.865, 0.5,  6.0, P0.p,       '%.2f', cb);
H.sh  = make_slider(fig, 'h [s]',        0.81,  0.0,  3.0, P0.h,       '%.2f', cb);
H.sd0 = make_slider(fig, 'd_0 [mm]',     0.755, 100,  500, P0.d0,      '%.0f', cb);
H.svH = make_slider(fig, 'v_H [mm/s]',   0.70,  0,    600, P0.vH0,     '%.0f', cb);
H.std = make_slider(fig, 'Totzeit [ms]', 0.645, 0,    300, P0.td*1000, '%.0f', cb);

H.pop = uicontrol('Parent', fig, 'Style', 'popupmenu', 'Units', 'normalized', ...
    'Position', [0.66 0.585 0.32 0.04], 'Value', 1, 'Callback', cb, ...
    'String', {'1: Vordermann faehrt an (Sprung bei 1 s)', ...
               '2: Start mit zu grossem Abstand (+400 mm)', ...
               '3: Mitfahren, Vordermann bremst bis Stillstand'});

H.chk = uicontrol('Parent', fig, 'Style', 'checkbox', 'Units', 'normalized', ...
    'Position', [0.66 0.54 0.32 0.04], 'Value', 0, 'Callback', cb, ...
    'String', 'Begrenzungen (a_max = 300, v_max = 400)');

H.info = uicontrol('Parent', fig, 'Style', 'text', 'Units', 'normalized', ...
    'Position', [0.66 0.03 0.33 0.50], 'HorizontalAlignment', 'left', ...
    'FontName', 'Courier', 'FontSize', 9, 'String', '');

guidata(fig, H);
update(fig);
end


% ======================================================================
%  Oberflaeche
% ======================================================================

function S = make_slider(fig, label, y, lo, hi, val, fmt, cb)
S.fmt = fmt;
uicontrol('Parent', fig, 'Style', 'text', 'Units', 'normalized', ...
    'Position', [0.66 y 0.10 0.035], 'String', label, ...
    'HorizontalAlignment', 'left');
S.s = uicontrol('Parent', fig, 'Style', 'slider', 'Units', 'normalized', ...
    'Position', [0.76 y + 0.005 0.15 0.03], ...
    'Min', lo, 'Max', hi, 'Value', val, 'Callback', cb);
S.t = uicontrol('Parent', fig, 'Style', 'text', 'Units', 'normalized', ...
    'Position', [0.92 y 0.07 0.035], 'String', sprintf(fmt, val), ...
    'HorizontalAlignment', 'left');
end

function P = read_params(H)
P = default_params();
P.T     = get(H.sT.s,  'Value');
P.p     = get(H.sp.s,  'Value');
P.h     = get(H.sh.s,  'Value');
P.d0    = get(H.sd0.s, 'Value');
P.vH0   = get(H.svH.s, 'Value');
P.td    = get(H.std.s, 'Value') / 1000;
P.scen  = get(H.pop,   'Value');
P.limits = (get(H.chk, 'Value') == 1);
end

function update(fig)
H = guidata(fig);
P = read_params(H);
g = gains(P);

names = {'sT', 'sp', 'sh', 'sd0', 'svH', 'std'};
for i = 1:numel(names)
    S = H.(names{i});
    set(S.t, 'String', sprintf(S.fmt, get(S.s, 'Value')));
end

Rff = sim_run(P, g, true);
Rno = sim_run(P, g, false);
t = Rff.t;

% --- Abstand ---
cla(H.ax1); hold(H.ax1, 'on');
plot(H.ax1, [0 t(end)], [P.d0 P.d0], '-', 'Color', [0.6 0.6 0.6]);
plot(H.ax1, t, Rff.dw, 'k:', 'LineWidth', 1.3);
plot(H.ax1, t, Rno.d,  'r--', 'LineWidth', 1.5);
plot(H.ax1, t, Rff.d,  'b-',  'LineWidth', 1.8);
hold(H.ax1, 'off');
grid(H.ax1, 'on');
ylabel(H.ax1, 'Abstand d [mm]');
title(H.ax1, scenario_name(P.scen));
legend(H.ax1, {'d_0', 'Wunsch d_0 + h v_H', 'ohne Aufschaltung', 'mit Aufschaltung'}, ...
       'Location', 'best');

% --- Geschwindigkeiten ---
cla(H.ax2); hold(H.ax2, 'on');
plot(H.ax2, t, Rff.vH, '-', 'Color', [0.5 0.5 0.5], 'LineWidth', 1.3);
plot(H.ax2, t, Rno.v,  'r--', 'LineWidth', 1.5);
plot(H.ax2, t, Rff.v,  'b-',  'LineWidth', 1.8);
hold(H.ax2, 'off');
grid(H.ax2, 'on');
ylabel(H.ax2, 'Geschwindigkeit [mm/s]');
legend(H.ax2, {'v_H (Vordermann)', 'v_{ist} ohne Aufschaltung', 'v_{ist} mit Aufschaltung'}, ...
       'Location', 'best');

% --- Beschleunigungsvorgabe ---
cla(H.ax3); hold(H.ax3, 'on');
plot(H.ax3, t, Rno.a, 'r--', 'LineWidth', 1.5);
plot(H.ax3, t, Rff.a, 'b-',  'LineWidth', 1.8);
hold(H.ax3, 'off');
grid(H.ax3, 'on');
ylabel(H.ax3, 'a_{soll} [mm/s^2]');
xlabel(H.ax3, 't [s]');
legend(H.ax3, {'ohne Aufschaltung', 'mit Aufschaltung'}, 'Location', 'best');

linkaxes([H.ax1 H.ax2 H.ax3], 'x');
xlim(H.ax1, [0 t(end)]);

% --- Infotext ---
e_no = Rno.d(end) - Rno.dw(end);
e_ff = Rff.d(end) - Rff.dw(end);
e_th = -(g.k2 + g.k3) / g.k1 * Rno.vH(end);

L = {};
L{end+1} = 'Reglerparameter (L = k1):';
L{end+1} = sprintf('  k1  = %8.3f  1/s^2', g.k1);
L{end+1} = sprintf('  k2  = %8.3f  1/s',   g.k2);
L{end+1} = sprintf('  k3  = %8.3f  1/s',   g.k3);
L{end+1} = sprintf('  kff = %8.3f  1/s  (= k2 + k3)', g.kff);
L{end+1} = '';
L{end+1} = sprintf('Pole (ohne Totzeit): %s', num2str(real(g.poles).', '%.2f  '));
if any(real(g.poles) > -1e-6)
    L{end+1} = '*** Entwurf instabil ***';
end
if diverged(Rno) || diverged(Rff)
    L{end+1} = '*** Simulation divergiert (Totzeit zu gross?) ***';
end
L{end+1} = '';
L{end+1} = 'Abweichung am Ende (d - Wunsch):';
L{end+1} = sprintf('  ohne Aufschaltung: %8.1f mm', e_no);
L{end+1} = sprintf('  mit  Aufschaltung: %8.1f mm', e_ff);
L{end+1} = sprintf('  Theorie ohne:      %8.1f mm', e_th);
L{end+1} = '  (= -(k2+k3)/k1 * v_H)';
L{end+1} = '';
L{end+1} = 'Kleinster Abstand:';
L{end+1} = sprintf('  ohne Aufschaltung: %8.1f mm', min(Rno.d));
L{end+1} = sprintf('  mit  Aufschaltung: %8.1f mm', min(Rff.d));
L{end+1} = sprintf('  Mindestabstand d_0: %6.0f mm', P.d0);
set(H.info, 'String', L);
end

function s = scenario_name(k)
names = {'Szenario 1: Vordermann faehrt an', ...
         'Szenario 2: Start mit zu grossem Abstand', ...
         'Szenario 3: Mitfahren, Vordermann bremst'};
s = names{k};
end

function tf = diverged(R)
tf = any(~isfinite(R.d)) || max(abs(R.d)) > 1e5;
end


% ======================================================================
%  Modell und Simulation
% ======================================================================

function P = default_params()
P.T      = 0.3;      % Zeitkonstante des inneren Geschwindigkeitskreises [s]
P.p      = 2.0;      % dreifacher Pol bei -p [rad/s]
P.h      = 1.0;      % Zeitluecke [s]
P.d0     = 250;      % Mindestabstand [mm]
P.vH0    = 200;      % Geschwindigkeit des Vordermanns [mm/s]
P.td     = 0.0;      % Totzeit der Abstandsmessung [s]
P.scen   = 1;
P.limits = false;
P.dstart = 400;      % Szenario 2: zusaetzlicher Anfangsabstand [mm]
P.tend   = 20;       % Simulationsdauer [s]
P.dt     = 0.001;    % Schrittweite [s]
P.amax   = 300;      % [mm/s^2], nur mit Begrenzungen
P.vmax   = 400;      % [mm/s],   nur mit Begrenzungen
end

function g = gains(P)
g.k1  = -P.p^3 * P.T;
g.k3  = 3*P.p - 1/P.T + g.k1 * P.h;
g.k2  = 3*P.p^2 * P.T + g.k1 * P.h - g.k3;
g.kff = g.k2 + g.k3;
g.A   = [ 0     -1      0;
          0   -1/P.T  1/P.T;
        -g.k1  -g.k2  g.k1*P.h - g.k3];
g.poles = eig(g.A);
end

function vH = lead_speed(P, t)
switch P.scen
    case 1
        vH = P.vH0 * double(t >= 1);
    case 2
        vH = zeros(size(t));
    otherwise
        vH = P.vH0 * min(max(1 - (t - 3) / 4, 0), 1);
end
end

function R = sim_run(P, g, use_ff)
dt = P.dt;
N  = round(P.tend / dt) + 1;
t  = (0:N-1) * dt;
vH = lead_speed(P, t);
nd = round(P.td / dt);

if P.limits
    amax = P.amax;  vmax = P.vmax;  vmin = 0;
else
    amax = inf;     vmax = inf;     vmin = -inf;
end

d  = zeros(1, N);
v  = zeros(1, N);
vs = zeros(1, N);
a  = zeros(1, N);

switch P.scen
    case 1
        d(1) = P.d0;
    case 2
        d(1) = P.d0 + P.dstart;
    otherwise
        d(1)  = P.d0 + P.h * P.vH0;
        v(1)  = P.vH0;
        vs(1) = P.vH0;
end

for k = 1:N-1
    dm    = d(max(1, k - nd));            % verzoegerte Abstandsmessung
    dsoll = P.d0 + P.h * vs(k);
    ak = -g.k1 * (dm - dsoll) - g.k2 * v(k) - g.k3 * vs(k);
    if use_ff
        ak = ak + g.kff * vH(k);
    end
    ak = min(max(ak, -amax), amax);
    a(k) = ak;

    d(k+1)  = d(k)  + dt * (vH(k) - v(k));
    v(k+1)  = v(k)  + dt * (vs(k) - v(k)) / P.T;
    vs(k+1) = min(max(vs(k) + dt * ak, vmin), vmax);
end
a(N) = a(N-1);

R.t = t;  R.d = d;  R.v = v;  R.vs = vs;  R.a = a;  R.vH = vH;
R.dw = P.d0 + P.h * vH;                   % Wunschabstand
end


% ======================================================================
%  Selbsttest ohne Fenster
% ======================================================================

function selftest()
P = default_params();
for s = 1:3
    P.scen = s;
    g = gains(P);
    Rff = sim_run(P, g, true);
    Rno = sim_run(P, g, false);
    fprintf('Szenario %d\n', s);
    fprintf('  Pole:                   %s\n', num2str(real(g.poles).', '%.3f  '));
    fprintf('  k1, k2, k3, kff:        %.3f  %.3f  %.3f  %.3f\n', g.k1, g.k2, g.k3, g.kff);
    fprintf('  Endabweichung ohne/mit: %.2f / %.2f mm\n', ...
            Rno.d(end) - Rno.dw(end), Rff.d(end) - Rff.dw(end));
    fprintf('  kleinster Abstand o/m:  %.1f / %.1f mm  (d_0 = %g)\n', ...
            min(Rno.d), min(Rff.d), P.d0);
end
end