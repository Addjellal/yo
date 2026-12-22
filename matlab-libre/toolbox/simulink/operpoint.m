function op = operpoint(modele)
%OPERPOINT Le point de fonctionnement où part un modèle.
%   OP = OPERPOINT(MODELE) rend les valeurs initiales des états du modèle et
%   de ses entrées, un OPCOND.OPERATINGPOINT : OP.STATES(K).X est l'état du
%   bloc OP.STATES(K).BLOCK, OP.INPUTS(K).U la valeur du K-ième Inport,
%   nulle au départ. MODELE est le nom d'un modèle, ou un modèle par valeur.
%
%   Ce point n'est pas un équilibre : FINDOP en cherche un. OP est une
%   poignée ; COPY(OP) en fait un autre. LINEARIZE(MODELE,IO,OP) linéarise
%   autour de lui, SETXU en change les valeurs d'un coup, UPDATE(OP) suit
%   un modèle dont les blocs ont changé.
%
%   Les états sont rangés par chemin de bloc. N'y sont ni les états
%   internes de Memory, de Backlash et de Stateflow, ni ceux d'un retard
%   dont la longueur ou la remise vient d'un port.
%
%   Exemple :
%      m = new_system('cuve');
%      m = add_block(m, 'inport', 'debit');
%      m = add_block(m, 'integrator', 'niveau', 'InitialCondition', 1);
%      m = add_line(m, 'debit', 'niveau');
%      op = operpoint(m);
%      op.States(1).x                    % 1
%      op.Inputs(1).u                    % 0
%
%   Voir aussi FINDOP, OPERSPEC, GETXU, SETXU, LINEARIZE.
    if nargin < 1
        error('Simulink:Linearize:OperpointArguments', 'OPERPOINT(MODEL) requires a model.');
    end
    [modele, valeur] = matlibre_sl_modeleValeur(modele);
    op = opcond.OperatingPoint(valeur, matlibre_sl_fonctionnement('decrire', modele, 0), 0);
end
