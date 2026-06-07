require 'yaml'

pubspec = YAML.load(File.read(File.join(__dir__, '../pubspec.yaml')))

Pod::Spec.new do |s|
  s.name             = pubspec['name']
  s.version          = pubspec['version']
  s.summary          = pubspec['description']
  s.homepage         = 'https://github.com/ascent_games/checkers_engine'
  s.license          = { :type => 'MIT' }
  s.author           = 'ascent_games'
  s.source           = { :path => '.' }
  s.source_files     = 'Classes/**/*', '../../native/src/**/*.c', '../../native/include/**/*.h'
  s.public_header_files = 'Classes/**/*.h', '../../native/include/**/*.h'
  s.dependency 'Flutter'
  s.platform = :ios, '12.0'
  s.pod_target_xcconfig = {
    'DEFINES_MODULE' => 'YES',
    'EXCLUDED_ARCHS[sdk=iphonesimulator*]' => 'i386',
    'HEADER_SEARCH_PATHS' => '"${PODS_TARGET_SRCROOT}/../../native/include" "${PODS_TARGET_SRCROOT}/../../native/src/framework"'
  }
end
