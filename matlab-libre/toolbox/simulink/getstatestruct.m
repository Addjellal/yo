function s = getstatestruct(op)
%GETSTATESTRUCT Les états d'un point, dans la forme que lit SIM.
%   S = GETSTATESTRUCT(OP) rend une structure à champs time, nul, et
%   signals, un élément par état : values, dimensions, label ('CSTATE' ou
%   'DSTATE'), blockName, stateName, inReferencedModel et sampleTime. C'est
%   l'InitialState d'un modèle dont LoadInitialState vaut 'on'. Un tableau
%   de points rend un tableau de structures.
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x', 'InitialCondition', 3);
%      s = getstatestruct(operpoint(m));
%      s.signals.values                  % 3
%
%   Voir aussi GETINPUTSTRUCT, GETXU, OPERPOINT, SIM.
    s = repmat(struct('time', 0, 'signals', []), size(op));
    for k = 1:numel(op)
        opcond.matlibre_verifier(op(k), 'GETSTATESTRUCT');
        signaux = struct('values', {}, 'dimensions', {}, 'label', {}, 'blockName', {}, ...
                         'stateName', {}, 'inReferencedModel', {}, 'sampleTime', {});
        for e = reshape(op(k).States, 1, [])
            signaux(end + 1) = struct('values', e.x.', 'dimensions', e.Nx, ...
                                      'label', e.SampleType, 'blockName', e.Block, ...
                                      'stateName', e.StateName, 'inReferencedModel', ...
                                      e.inReferencedModel, 'sampleTime', e.Ts); %#ok<AGROW>
        end
        s(k).signals = signaux;
    end
end
