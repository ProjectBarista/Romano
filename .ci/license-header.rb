#!/usr/bin/env ruby
# frozen_string_literal: true

# Copyright 2024-2026 Citra Emulator Project / Azahar Emulator Project
# Copyright 2026 ProjectBarista contributors
# Licensed under GPLv3 or any later version
# Refer to the LICENSE.txt file included.

def git(*args)
  result = IO.popen(['git', *args], &:read)
  abort 'Could not inspect the pull request diff' unless $?.success?
  result
end

def header(revision, path)
  git('show', "#{revision}:#{path}").delete_prefix("\uFEFF").lines.first(15).map(&:strip)
end

def owners(lines)
  lines.filter_map { |line| line[%r{^// Copyright (?:\(C\) )?\d{4}(?:-\d{4})? (.+)$}, 1] }
end

def valid_license?(lines)
  return true if lines.include?('// SPDX-License-Identifier: GPL-3.0-or-later')

  [2, 3].any? do |version|
    file = version == 3 ? 'LICENSE.txt' : 'misc/licenses/gplv2.txt'
    lines.include?("// Licensed under GPLv#{version} or any later version") &&
      lines.include?("// Refer to the #{file} file included.")
  end
end

base, head = ENV.fetch('COMMIT_RANGE', 'origin/main...HEAD').split('...', 2)
abort 'Expected base...head commit range' unless base && head
base = git('merge-base', base, head).strip
changes = git('diff', '--name-status', '-z', '--diff-filter=ACMR', '-M', base, head, '--', 'src').split("\0")
errors = []
until changes.empty?
  status = changes.shift
  previous = changes.shift
  path = status.start_with?('R', 'C') ? changes.shift : previous
  next unless path.end_with?('.c', '.cpp', '.cpp.in', '.frag', '.h', '.hpp', '.h.in',
                             '.inc', '.kt', '.kts', '.m', '.mm', '.vert')

  current = header(head, path)
  if status != 'A'
    original = header(base, previous)
    # Preserve inherited notices, including upstream files with different licenses.
    next if current.first(3) == original.first(3)
    missing = owners(original).reject { |owner| owners(current).any? { |line| line.include?(owner) } }
    errors << "#{path} dropped attribution to #{missing.join(', ')}" unless missing.empty?
  end
  errors << "#{path} needs a copyright notice and license" if owners(current).empty? || !valid_license?(current)
end

unless errors.empty?
  warn errors.join("\n")
  abort 'For new Romano code use GPL-3.0-or-later and credit the actual copyright holder.'
end
puts 'Romano license headers passed.'
