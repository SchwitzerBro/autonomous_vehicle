
clear; clc; close all;

%% Simulationsparameter
d_soll = 0.2;       % Sollabstand [m]
v_hind = 1;       % Hindernisgeschwindigkeit [m/s]

T_werte = [0.05 0.1 0.5];

pole = {
    [-0.4 -0.6 -0.8]
    [-0.8 -1.2 -1.6]
    [-1.5 -2.0 -2.5]
};

t = 0:0.01:15;

% Anfangszustand
x0 = [2; 1; 1];

% Gewünschter stationärer Zustand
xref = [d_soll; v_hind; v_hind];

%% Simulation
figure;
tiledlayout(1,3);

for i = 1:length(T_werte)

    T = T_werte(i);

    % Zustandsraummodell
    A = [0 -1 0;
         0 -1/T 1/T;
         0  0   0];

    B = [0; 0; 1];
    E = [1; 0; 0];

    nexttile;
    hold on;
    grid on;

    for j = 1:length(pole)

        % Regler berechnen
        K = place(A,B,pole{j});

        % Geschlossener Regelkreis
        Acl = A - B*K;

        % Referenz und Hindernisgeschwindigkeit
        q = K*xref;

        sys = ss(Acl,[B E],eye(3),zeros(3,2));

        u = [q*ones(length(t),1), ...
             v_hind*ones(length(t),1)];

        % Simulation
        [y,~,~] = lsim(sys,u,t,x0);

        % Abstand darstellen
        plot(t,y(:,1),'LineWidth',1.5);

    end

    yline(d_soll,'k--','Sollabstand');

    title(['T = ',num2str(T),' s']);
    xlabel('Zeit [s]');
    ylabel('Abstand [m]');

    legend('Langsame Pole','Mittlere Pole', ...
           'Schnelle Pole','Sollabstand', ...
           'Location','best');
end

sgtitle('Vergleich des Abstandsregelkreises');
