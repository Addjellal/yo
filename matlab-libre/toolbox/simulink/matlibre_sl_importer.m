function [importees, existantes] = matlibre_sl_importer(f, section, noms, valeurs, action, dire)
%MATLIBRE_SL_IMPORTER Range des variables dans un dictionnaire de données.
%   [IMPORTEES,EXISTANTES] = MATLIBRE_SL_IMPORTER(F,SECTION,NOMS,VALEURS,
%   ACTION,DIRE) les range dans la SECTION du dictionnaire ouvert F et rend
%   les noms rangés, puis ceux que le dictionnaire portait déjà et que
%   l'ACTION 'none' a gardés tels quels ; DIRE vrai les annonce par un
%   avertissement. 'overwrite' les remplace ; 'error' refuse, sans rien
%   importer, si une seule existe. SECTION vide : 'Configurations' pour un
%   SIMULINK.CONFIGSET, 'Design Data' pour le reste. C'est le travail
%   commun de IMPORTFROMBASEWORKSPACE et de IMPORTFROMFILE.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      f = [tempname() '.sldd'];
%      matlibre_sl_dictionnaire('creer', f);
%      matlibre_sl_importer(f, 'Design Data', {'a', 'b'}, {1, 2}, 'none', true)
%      matlibre_sl_dictionnaire('fermer', {f}, '-discard');
%      delete(f);
%
%   Voir aussi SIMULINK.DATA.DICTIONARY, SIMULINK.DATA.DICTIONARY.SECTION.
    action = char(action);
    if ~any(strcmp(action, {'none', 'overwrite', 'error'}))
        error('SLDD:sldd:InvalidArguments', ...
              ['L''option existingVarsAction vaut ''none'', ''overwrite'' ou ''error'' ; pas ' ...
               '''%s''.'], action);
    end
    sections = repmat({section}, size(noms));
    deja = false(size(noms));
    for k = 1:numel(noms)
        if isempty(section)
            sections{k} = 'Design Data';
            if isa(valeurs{k}, 'Simulink.ConfigSet')
                sections{k} = 'Configurations';
            end
        end
        deja(k) = matlibre_sl_dictionnaire('existe', f, sections{k}, noms{k});
    end
    if any(deja) && strcmp(action, 'error')
        error('SLDD:sldd:DuplicateEntry', ...
              ['Le dictionnaire ''%s'' porte deja : %s. Rien n''est importe ' ...
               '(existingVarsAction vaut ''error'').'], f, strjoin(noms(deja), ', '));
    end
    gardees = deja & strcmp(action, 'none');
    for k = find(~gardees)
        matlibre_sl_dictionnaire('ecrire', f, sections{k}, noms{k}, valeurs{k});
    end
    importees = reshape(noms(~gardees), [], 1);
    existantes = reshape(noms(gardees), [], 1);
    if dire && any(gardees)
        warning('SLDD:sldd:ExistingVariables', ...
                'Le dictionnaire porte deja ces entrees, gardees telles quelles : %s.', ...
                strjoin(noms(gardees), ', '));
    end
end
