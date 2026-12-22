function spec = addoutputspec(spec, bloc, port)
%ADDOUTPUTSPEC Ajoute une exigence sur un signal du modèle.
%   SPEC = ADDOUTPUTSPEC(SPEC,BLOC,PORT) ajoute à SPEC.OUTPUTS le signal qui
%   sort du port PORT de BLOC, donné par son chemin : FINDOP peut alors lui
%   imposer une valeur (Known, y) ou des bornes (Min, Max), comme à un
%   Outport du modèle. Un tableau de SPEC les reçoit toutes.
%
%   SPEC est une poignée : celle qu'on donne change aussi.
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x');
%      m = add_line(add_block(m, 'gain', 'g', 'Gain', 4), 'x', 'g');
%      spec = addoutputspec(operspec(m), 'm/g', 1);
%      set(spec.Outputs(1), 'Known', 1, 'y', 2);
%      op = findop(m, spec, findopOptions('DisplayReport', 'off'));
%      op.States(1).x                    % 0.5
%
%   Voir aussi OPERSPEC, FINDOP.
    if nargin < 3 || ~isa(spec, 'opcond.OperatingSpec') || isempty(spec)
        error('Simulink:Linearize:AddoutputspecArguments', ...
              'ADDOUTPUTSPEC(SPEC,BLOCK,PORT) requires a specification returned by OPERSPEC.');
    end
    modele = spec(1).Modele;
    if isempty(modele)
        modele = spec(1).Model;
    end
    [~, ~, ~, ~, T] = matlibre_sl_etats(matlibre_sl_modele(modele));
    bloc = char(bloc);
    plage = matlibre_sl_fonctionnement('port', T, bloc, double(port));
    if ~any(strcmp(T.chemins, bloc))
        bloc = [T.nom '/' bloc];
    end
    e = struct('Block', bloc, 'PortNumber', double(port), 'rangs', plage);
    for k = 1:numel(spec)
        spec(k).Outputs = [spec(k).Outputs; opcond.OutputSpec(e, false)];
    end
end
