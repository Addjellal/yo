function deleteSignal(ids)
%SIMULINK.SDI.DELETESIGNAL Efface des signaux de l'inspecteur.
%   SIMULINK.SDI.DELETESIGNAL(IDS) efface de leur passage les signaux dont
%   IDS porte les identifiants. Effacer un bus efface ses éléments.
%
%   Exemple :
%      a = timeseries([1; 2], [0 1], 'Name', 'a');
%      b = timeseries([3; 4], [0 1], 'Name', 'b');
%      [id, ~, ids] = Simulink.sdi.createRun('Essai', 'vars', a, b);
%      Simulink.sdi.deleteSignal(ids(1));
%      Simulink.sdi.getRun(id).SignalCount      % 1
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.DELETERUN, SIMULINK.SDI.RUN.
    signaux = cell(1, numel(ids));
    for k = 1:numel(ids)
        signaux{k} = Simulink.sdi.getSignal(ids(k));
    end
    for k = 1:numel(signaux)
        if ~isvalid(signaux{k})
            continue   % parti avec le bus qui le portait
        end
        passage = matlibre_sdi_depot('passage', signaux{k}.RunID);
        passage.matlibre_poser('matlibre_signaux', ...
                               sans(passage.matlibre_signaux, signaux{k}.ID));
    end
end

% La liste, sans le signal ID ; un bus que cela vide s'en va avec lui.
function reste = sans(liste, id)
    reste = {};
    for k = 1:numel(liste)
        s = liste{k};
        if s.ID == id
            effacer(s);
            continue
        end
        if s.matlibre_groupe
            enfants = sans(s.matlibre_enfants, id);
            if numel(enfants) < numel(s.matlibre_enfants)
                s.matlibre_poser('matlibre_enfants', enfants);
            end
            if isempty(enfants)
                effacer(s);
                continue
            end
        end
        reste{end + 1} = s; %#ok<AGROW>
    end
end

function effacer(signal)
    for s = matlibre_sdi_arbre({signal})
        matlibre_sdi_depot('rayer', s{1}.ID);
        delete(s{1});
    end
end
