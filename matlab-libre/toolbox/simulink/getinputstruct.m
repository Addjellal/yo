function s = getinputstruct(op)
%GETINPUTSTRUCT Les entrées d'un point, dans la forme que lit SIM.
%   S = GETINPUTSTRUCT(OP) rend une structure à champs time, nul, et
%   signals, un élément par Inport du modèle : values et dimensions. C'est
%   l'ExternalInput d'un modèle dont LoadExternalInput vaut 'on'. Un tableau
%   de points rend un tableau de structures.
%
%   Exemple :
%      m = add_block(new_system('m'), 'inport', 'u');
%      s = getinputstruct(operpoint(m));
%      s.signals.values                  % 0
%
%   Voir aussi GETSTATESTRUCT, GETXU, OPERPOINT, SIM.
    s = repmat(struct('time', 0, 'signals', []), size(op));
    for k = 1:numel(op)
        opcond.matlibre_verifier(op(k), 'GETINPUTSTRUCT');
        signaux = struct('values', {}, 'dimensions', {});
        for e = reshape(op(k).Inputs, 1, [])
            signaux(end + 1) = struct('values', e.u.', 'dimensions', e.Nu); %#ok<AGROW>
        end
        s(k).signals = signaux;
    end
end
